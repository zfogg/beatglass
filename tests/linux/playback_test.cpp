#include <catch2/catch_test_macros.hpp>
#include "audio/playback_session.hpp"
#include "beatglass/capture/detail/pipewire_playback_handshake.hpp"
#include "beatglass/capture/linux_playback.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include "platform/audio_backends.hpp"
#include "platform/linux/playback_driver.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using beatglass::linux_audio::PlaybackBackendKind;
using beatglass::platform::PlaybackDriver;

class ScopedEnvVar {
public:
  ScopedEnvVar(const char* name, const char* value) : name_(name) {
    if (const char* existing = std::getenv(name)) {
      had_previous_ = true;
      previous_ = existing;
    }
    if (value) {
      setenv(name_.c_str(), value, 1);
    } else {
      unsetenv(name_.c_str());
    }
  }
  ~ScopedEnvVar() {
    if (had_previous_) {
      setenv(name_.c_str(), previous_.c_str(), 1);
    } else {
      unsetenv(name_.c_str());
    }
  }
  ScopedEnvVar(const ScopedEnvVar&) = delete;
  ScopedEnvVar& operator=(const ScopedEnvVar&) = delete;

private:
  std::string name_;
  std::string previous_;
  bool had_previous_{false};
};

class FakePlaybackDriver final : public PlaybackDriver {
public:
  FakePlaybackDriver(std::string name, bool fail_open = false, std::vector<float>* sink = nullptr)
      : name_(std::move(name)), fail_open_(fail_open), sink_(sink) {}

  std::string backend_name() const override { return open_ ? name_ : std::string{}; }
  bool open(int device_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    if (fail_open_ || !rate || !channels || !max_samples || device_id == 99) {
      error = "simulated open failure";
      return false;
    }
    opened_device = device_id;
    open_ = true;
    return true;
  }
  bool write(std::span<const float> samples) noexcept override {
    if (!open_ || paused_) return false;
    if (sink_) sink_->insert(sink_->end(), samples.begin(), samples.end());
    return true;
  }
  bool pause() noexcept override {
    if (!open_) return false;
    paused_ = true;
    return true;
  }
  bool resume() noexcept override {
    if (!open_) return false;
    paused_ = false;
    return true;
  }
  void close() noexcept override {
    open_ = false;
    paused_ = false;
  }
  bool is_open() const noexcept override { return open_; }

  int opened_device{-1};

private:
  std::string name_;
  bool fail_open_{false};
  bool open_{false};
  bool paused_{false};
  std::vector<float>* sink_{};
};

struct TestChannelReducer {
  bool operator()(std::span<const float> input, std::size_t channels,
                  std::span<float> output) const noexcept {
    if (channels == 0 || input.empty() || input.size() % channels != 0) return false;
    const std::size_t frames = input.size() / channels;
    if (output.size() != frames) return false;
    for (const float s : input) {
      if (!std::isfinite(s)) return false;
    }
    std::size_t best_ch = 0;
    double best_energy = -1.0;
    for (std::size_t ch = 0; ch < channels; ++ch) {
      double energy = 0.0;
      for (std::size_t f = 0; f < frames; ++f) {
        const double v = static_cast<double>(input[f * channels + ch]);
        energy += v * v;
      }
      if (energy > best_energy) {
        best_energy = energy;
        best_ch = ch;
      }
    }
    for (std::size_t f = 0; f < frames; ++f) {
      output[f] = input[f * channels + best_ch];
    }
    return true;
  }
};

struct FakeTrackerBehavior {
  int constructions{0};
  int destructions{0};
  int process_calls{0};
  bool throw_on_construct{false};
  bool throw_on_process{false};
  std::optional<float> next_bpm{120.0f};
  bool clear_on_discontinuity{true};
  std::uint64_t last_epoch{0};
  std::uint64_t last_first_frame{0};
  bool last_discontinuity{false};
};

FakeTrackerBehavior* g_fake_tracker = nullptr;

class FakeTempoTracker {
public:
  explicit FakeTempoTracker(std::uint32_t sample_rate) {
    if (sample_rate == 0 || (g_fake_tracker && g_fake_tracker->throw_on_construct)) {
      throw std::invalid_argument("simulated tracker construction failure");
    }
    if (g_fake_tracker) ++g_fake_tracker->constructions;
  }
  ~FakeTempoTracker() {
    if (g_fake_tracker) ++g_fake_tracker->destructions;
  }
  void process(std::span<const float>, std::uint64_t epoch, std::uint64_t first_frame,
               bool discontinuity) {
    if (g_fake_tracker) {
      ++g_fake_tracker->process_calls;
      g_fake_tracker->last_epoch = epoch;
      g_fake_tracker->last_first_frame = first_frame;
      g_fake_tracker->last_discontinuity = discontinuity;
      if (g_fake_tracker->throw_on_process) {
        throw std::overflow_error("simulated tracker process overflow");
      }
      if (discontinuity && g_fake_tracker->clear_on_discontinuity) {
        estimate_.bpm.reset();
        return;
      }
      estimate_.bpm = g_fake_tracker->next_bpm;
    }
  }
  beatglass::TempoEstimate estimate() const { return estimate_; }

private:
  beatglass::TempoEstimate estimate_{};
};
} // namespace

TEST_CASE("linux playback backend name parsing covers PipeWire, PulseAudio, and ALSA") {
  using beatglass::linux_audio::backend_name;
  using beatglass::linux_audio::parse_backend_name;
  static_assert(noexcept(parse_backend_name("pipewire")));
  CHECK(parse_backend_name("auto") == PlaybackBackendKind::auto_select);
  CHECK(parse_backend_name("PipeWire") == PlaybackBackendKind::pipewire);
  CHECK(parse_backend_name("pw") == PlaybackBackendKind::pipewire);
  CHECK(parse_backend_name("pulseaudio") == PlaybackBackendKind::pulseaudio);
  CHECK(parse_backend_name("pulse") == PlaybackBackendKind::pulseaudio);
  CHECK(parse_backend_name("pa") == PlaybackBackendKind::pulseaudio);
  CHECK(parse_backend_name("ALSA") == PlaybackBackendKind::alsa);
  CHECK_FALSE(parse_backend_name("invalid").has_value());
  CHECK(std::string(backend_name(PlaybackBackendKind::pipewire)) == "PipeWire");
  CHECK(std::string(backend_name(PlaybackBackendKind::pulseaudio)) == "PulseAudio");
  CHECK(std::string(backend_name(PlaybackBackendKind::alsa)) == "ALSA");
}

TEST_CASE("shared PlatformPlaybackSession coordinates PCM queue, pause/resume, and driver lifecycle") {
  std::vector<float> rendered;
  beatglass::desktop::PlatformPlaybackSession session([&]() -> std::unique_ptr<PlaybackDriver> {
    return std::make_unique<FakePlaybackDriver>("PulseAudio", false, &rendered);
  });

  std::string error;
  REQUIRE(session.start(48000, 2, 1024, 1, error));
  CHECK(error.empty());
  CHECK(session.active_backend_name() == "PulseAudio");

  const std::array<float, 4> pcm{0.25f, -0.25f, 0.5f, -0.5f};
  beatglass::AudioBlock block{};
  block.epoch = 1;
  block.format.sample_rate = 48000;
  block.format.channels = 2;
  block.samples = pcm;
  REQUIRE(session.submit(block));
  std::array<float, 4> scratch{};
  REQUIRE(session.render(scratch));
  CHECK(rendered.size() == 4);
  CHECK(rendered[0] == 0.25f);

  // Epoch mismatch / invalid format blocks fail closed cleanly.
  beatglass::AudioBlock wrong_epoch = block;
  wrong_epoch.epoch = 99;
  REQUIRE(session.submit(wrong_epoch));
  REQUIRE(session.render(scratch));

  REQUIRE(session.pause());
  CHECK(session.state() == beatglass::PlaybackState::paused);
  CHECK_FALSE(session.submit(block));
  REQUIRE(session.resume());
  CHECK(session.state() == beatglass::PlaybackState::playing);
  session.stop();
  CHECK(session.state() == beatglass::PlaybackState::stopped);
  CHECK(session.active_backend_name().empty());
}

TEST_CASE("shared PlatformPlaybackSession rejects unavailable device IDs and invalid formats") {
  beatglass::desktop::PlatformPlaybackSession session([]() -> std::unique_ptr<PlaybackDriver> {
    return std::make_unique<FakePlaybackDriver>("ALSA", false);
  });
  std::string error;
  CHECK_FALSE(session.start_device(0, 0, 2, 1024, 1, error));
  CHECK_FALSE(error.empty());
  CHECK_FALSE(session.start_device(0, 48000, 0, 1024, 1, error));
  CHECK_FALSE(session.start_device(0, 48000, 2, 0, 1, error));
  CHECK_FALSE(session.start_device(0, 48000, 2, 1024, 0, error));
  CHECK_FALSE(session.start_device(99, 48000, 2, 1024, 2, error));
  CHECK_FALSE(error.empty());
  REQUIRE(session.start_device(1, 48000, 2, 1024, 3, error));
  CHECK(session.active_backend_name() == "ALSA");
  session.stop();
}

TEST_CASE("BEATGLASS_AUDIO_BACKEND selects matching backend consistently for creation and enumeration") {
  const auto available = beatglass::linux_audio::available_playback_backends();
  for (const auto kind : available) {
    const std::string expected_name = beatglass::linux_audio::backend_name(kind);
    ScopedEnvVar env("BEATGLASS_AUDIO_BACKEND", expected_name.c_str());
    auto backend = beatglass::linux_audio::make_playback_backend(PlaybackBackendKind::auto_select);
    REQUIRE(backend != nullptr);
    CHECK(backend->kind() == kind);

    const auto devices =
        beatglass::linux_audio::enumerate_linux_playback_devices(PlaybackBackendKind::auto_select);
    for (std::size_t i = 0; i < devices.size(); ++i) {
      CHECK(devices[i].id == static_cast<int>(i));
      CHECK(devices[i].backend == kind);
      CHECK_FALSE(devices[i].native_id.empty());
    }

    const auto platform_devices = beatglass::platform::enumerate_playback_devices();
    REQUIRE(platform_devices.size() == devices.size());
    for (std::size_t i = 0; i < platform_devices.size(); ++i) {
      CHECK(platform_devices[i].id == static_cast<int>(i));
      CHECK(platform_devices[i].backend_label == expected_name);
    }

    // LinuxPlaybackDriver::open(-1, ...) must honor BEATGLASS_AUDIO_BACKEND instead of falling
    // back to another backend on invalid open parameters or when opening the default device.
    auto driver = beatglass::platform::make_playback_driver();
    REQUIRE(driver != nullptr);
    std::string err;
    CHECK_FALSE(driver->open(-1, 0, 2, 1024, err));
    CHECK(err.find(expected_name) != std::string::npos);
    CHECK_FALSE(driver->open(999999, 48000, 2, 1024, err));
    CHECK_FALSE(err.empty());
  }
}

TEST_CASE("compiled Linux playback backends reject invalid open formats and closed operations") {
  const auto available = beatglass::linux_audio::available_playback_backends();
  const std::array<float, 4> stereo_frame{0.1f, -0.1f, 0.2f, -0.2f};
  for (const auto kind : available) {
    auto backend = beatglass::linux_audio::make_playback_backend(kind);
    REQUIRE(backend != nullptr);
    CHECK_FALSE(backend->is_open());
    CHECK_FALSE(backend->write(stereo_frame));
    CHECK_FALSE(backend->pause());
    CHECK_FALSE(backend->resume());

    std::string err;
    CHECK_FALSE(backend->open("", 0, 2, 1024, err));
    CHECK_FALSE(err.empty());
    CHECK_FALSE(backend->open("", 48000, 0, 1024, err));
    CHECK_FALSE(backend->open("", 48000, 2, 0, err));
    CHECK_FALSE(backend->is_open());
    backend->close();
    backend->close();
  }

  ScopedEnvVar clear_env("BEATGLASS_AUDIO_BACKEND", nullptr);
  const auto devices = beatglass::platform::enumerate_playback_devices();
  for (std::size_t i = 0; i < devices.size(); ++i) {
    CHECK(devices[i].id == static_cast<int>(i));
    CHECK_FALSE(devices[i].native_id.empty());
    CHECK_FALSE(devices[i].backend_label.empty());
  }
}

TEST_CASE("LiveTempoPipeline tolerates bounded future clock skew, catches tracker exceptions, avoids silence/staleness thrashing, and preserves discontinuity blocks") {
  using Pipeline =
      beatglass::LiveTempoPipeline<std::chrono::steady_clock, FakeTempoTracker, TestChannelReducer>;

  FakeTrackerBehavior behavior;
  g_fake_tracker = &behavior;

  Pipeline pipeline("unit-test-live");
  const std::vector<float> active_pcm(480 * 2, 0.5f);  // 10 ms at 48 kHz stereo
  const std::vector<float> silent_pcm(4800 * 2, 0.0f); // 100 ms at 48 kHz stereo

  auto make_chunk = [&](std::span<const float> pcm, std::uint64_t epoch, std::uint64_t frame,
                        std::uint64_t host_ns, bool disc = false,
                        std::uint32_t rate = 48000, std::uint32_t ch = 2) {
    beatglass::LiveCaptureChunk c{};
    c.epoch = epoch;
    c.first_frame = frame;
    c.host_time_ns = host_ns;
    c.host_time_valid = true;
    c.sample_rate = rate;
    c.channels = ch;
    c.discontinuity = disc;
    c.samples = pcm;
    return c;
  };

  // 1. Steady-state ingest publishes BPM and tolerates modest future clock skew (e.g. 15 ms during FIFO drain).
  const std::uint64_t t0 = 5'000'000'000ULL;
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 1, 0, t0), t0));
  REQUIRE(pipeline.bpm().has_value());
  CHECK(*pipeline.bpm() == 120.0f);
  auto upd = pipeline.take_update();
  REQUIRE(upd.has_value());
  REQUIRE(upd->snapshot != nullptr);
  CHECK(upd->snapshot->bpm == 120.0f);

  const int constructions_before_skew = behavior.constructions;
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 1, 480, t0 + 15'000'000ULL), t0));
  CHECK(pipeline.bpm().has_value());
  CHECK(behavior.constructions == constructions_before_skew);

  // Excessive future skew (> 50 ms) still clears safely.
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 1, 960, t0 + 100'000'000ULL), t0));
  CHECK_FALSE(pipeline.bpm().has_value());
  upd = pipeline.take_update();
  REQUIRE(upd.has_value());
  CHECK(upd->snapshot == nullptr);

  // 2. Discontinuity clears published BPM WITHOUT destroying the live tracker or discarding the new epoch's first block.
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 2, 0, t0 + 20'000'000ULL), t0 + 20'000'000ULL));
  REQUIRE(pipeline.bpm().has_value());
  (void)pipeline.take_update();
  const int constructions_before_disc = behavior.constructions;
  const int destructions_before_disc = behavior.destructions;
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 3, 0, t0 + 30'000'000ULL, /*disc=*/true),
                          t0 + 30'000'000ULL));
  CHECK(behavior.constructions == constructions_before_disc);
  CHECK(behavior.destructions == destructions_before_disc);
  CHECK(behavior.last_epoch == 3);
  CHECK(behavior.last_discontinuity);
  CHECK_FALSE(pipeline.bpm().has_value());
  upd = pipeline.take_update();
  REQUIRE(upd.has_value());
  CHECK(upd->snapshot == nullptr);

  // Next block in epoch 3 reuses the SAME tracker without reallocation.
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 3, 480, t0 + 40'000'000ULL, false),
                          t0 + 40'000'000ULL));
  CHECK(behavior.constructions == constructions_before_disc);
  REQUIRE(pipeline.bpm().has_value());
  (void)pipeline.take_update();

  // 3. Continuous silence clears ONCE after 1s and does NOT reallocate tracker or thrash invalidations.
  std::uint64_t ts = t0 + 100'000'000ULL;
  std::uint64_t frame = 960;
  for (int i = 0; i < 10; ++i) {
    REQUIRE(pipeline.ingest(make_chunk(silent_pcm, 3, frame, ts), ts));
    frame += 4800;
    ts += 100'000'000ULL;
  }
  CHECK_FALSE(pipeline.bpm().has_value());
  const int constructions_after_silence = behavior.constructions;
  const int calls_after_silence = behavior.process_calls;
  const std::uint64_t inv_after_silence = pipeline.invalidation_generation();
  for (int i = 0; i < 20; ++i) {
    REQUIRE(pipeline.ingest(make_chunk(silent_pcm, 3, frame, ts), ts));
    frame += 4800;
    ts += 100'000'000ULL;
  }
  CHECK(behavior.constructions == constructions_after_silence);
  CHECK(behavior.process_calls == calls_after_silence);
  CHECK(pipeline.invalidation_generation() == inv_after_silence);

  // 4. check_staleness() clears ONCE after > 1s of no audio and stops incrementing invalidations.
  REQUIRE(pipeline.ingest(make_chunk(active_pcm, 3, frame, ts), ts));
  REQUIRE(pipeline.bpm().has_value());
  (void)pipeline.take_update();
  CHECK(pipeline.check_staleness(ts + 500'000'000ULL));
  CHECK(pipeline.bpm().has_value());
  CHECK(pipeline.check_staleness(ts + 1'100'000'000ULL));
  CHECK_FALSE(pipeline.bpm().has_value());
  const std::uint64_t inv_after_stale = pipeline.invalidation_generation();
  CHECK(pipeline.check_staleness(ts + 2'000'000'000ULL));
  CHECK(pipeline.check_staleness(ts + 3'000'000'000ULL));
  CHECK(pipeline.invalidation_generation() == inv_after_stale);

  // 5. Tracker constructor and process() exceptions return false instead of terminating.
  behavior.throw_on_construct = true;
  CHECK_FALSE(pipeline.ingest(make_chunk(active_pcm, 4, 0, ts + 4'000'000'000ULL),
                              ts + 4'000'000'000ULL));
  CHECK_FALSE(pipeline.bpm().has_value());
  behavior.throw_on_construct = false;

  behavior.throw_on_process = true;
  CHECK_FALSE(pipeline.ingest(make_chunk(active_pcm, 4, 480, ts + 4'010'000'000ULL),
                              ts + 4'010'000'000ULL));
  CHECK_FALSE(pipeline.bpm().has_value());
  behavior.throw_on_process = false;

  // 6. Non-finite (NaN) PCM fails closed and clears presentation.
  std::vector<float> nan_pcm = active_pcm;
  nan_pcm[1] = std::numeric_limits<float>::quiet_NaN();
  CHECK_FALSE(pipeline.ingest(make_chunk(nan_pcm, 4, 960, ts + 4'020'000'000ULL),
                              ts + 4'020'000'000ULL));
  CHECK_FALSE(pipeline.bpm().has_value());

  g_fake_tracker = nullptr;
}

namespace {
using beatglass::linux_audio::PlaybackBackend;
using beatglass::linux_audio::PlaybackDevice;
using beatglass::linux_audio::detail::PlaybackFormatStatus;
using beatglass::linux_audio::detail::PlaybackHandshake;
using beatglass::linux_audio::detail::PlaybackHandshakeStatus;
using beatglass::linux_audio::detail::PlaybackStreamState;
using beatglass::linux_audio::detail::run_playback_handshake;

struct DaemonEvent {
  enum class Kind { state_changed, param_changed, destroy, core_error };
  Kind kind{Kind::state_changed};
  PlaybackStreamState old_state{PlaybackStreamState::unconnected};
  PlaybackStreamState new_state{PlaybackStreamState::connecting};
  PlaybackFormatStatus format{PlaybackFormatStatus::valid};
  int error_code{0};
  std::string message;
  std::chrono::milliseconds delay{0};
};

struct SimulatedPipeWireStats {
  int open_calls{0};
  int close_calls{0};
  bool saw_dont_reconnect{false};
  bool saw_dont_fallback{false};
  std::string last_native_id;
  bool open_after_teardown{false};
};

// Simulates PipeWirePlaybackBackend::open() using the real PlaybackHandshake
// state machine and run_playback_handshake() wait loop against an asynchronous
// daemon thread that delivers control events after pw_stream_connect succeeds.
class SimulatedPipeWireBackend final : public PlaybackBackend {
public:
  SimulatedPipeWireBackend(std::vector<DaemonEvent> script,
                           std::chrono::milliseconds timeout,
                           SimulatedPipeWireStats* stats)
      : script_(std::move(script)), timeout_(timeout), stats_(stats) {}

  ~SimulatedPipeWireBackend() override { close(); }

  PlaybackBackendKind kind() const noexcept override { return PlaybackBackendKind::pipewire; }
  std::vector<PlaybackDevice> enumerate_devices() const override { return {}; }

  bool open(const std::string& native_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    if (stats_) {
      ++stats_->open_calls;
      stats_->last_native_id = native_id;
      stats_->saw_dont_reconnect = !native_id.empty();
      stats_->saw_dont_fallback = !native_id.empty();
    }
    if (!rate || !channels || !max_samples) {
      error = "Invalid PipeWire playback format";
      return false;
    }

    std::unique_lock<std::mutex> lock(mutex_);
    stop_daemon_ = false;
    const auto deadline = std::chrono::steady_clock::now() + timeout_;
    const bool ready = run_playback_handshake(
        handshake_, waiting_, timeout_,
        [&]() -> int {
          // Simulate synchronous UNCONNECTED -> CONNECTING inside pw_stream_connect,
          // then spawn the async daemon thread to deliver the scripted events.
          handshake_.on_state_changed(PlaybackStreamState::unconnected,
                                      PlaybackStreamState::connecting);
          daemon_thread_ = std::thread([this]() { run_daemon(); });
          return 0;
        },
        [&]() -> int {
          const auto status = cv_.wait_until(lock, deadline);
          return (status == std::cv_status::timeout) ? -ETIMEDOUT : 0;
        });
    if (ready) {
      open_.store(true, std::memory_order_release);
    }
    const std::string handshake_error = handshake_.error();
    lock.unlock();

    if (!ready) {
      error = handshake_error.empty() ? "PipeWire playback stream failed to become ready"
                                      : handshake_error;
      close();
      if (stats_) {
        stats_->open_after_teardown = is_open();
      }
      return false;
    }
    error.clear();
    return true;
  }

  bool write(std::span<const float>) noexcept override { return is_open(); }
  bool pause() noexcept override { return is_open(); }
  bool resume() noexcept override { return is_open(); }

  void close() noexcept override {
    open_.store(false, std::memory_order_release);
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stop_daemon_ = true;
      waiting_ = false;
    }
    cv_.notify_all();
    if (daemon_thread_.joinable()) {
      daemon_thread_.join();
    }
    handshake_.reset();
    if (stats_) {
      ++stats_->close_calls;
    }
  }

  bool is_open() const noexcept override { return open_.load(std::memory_order_acquire); }

private:
  void run_daemon() {
    for (const auto& ev : script_) {
      if (ev.delay.count() > 0) {
        std::this_thread::sleep_for(ev.delay);
      }
      std::lock_guard<std::mutex> lock(mutex_);
      if (stop_daemon_) return;
      bool changed = false;
      switch (ev.kind) {
        case DaemonEvent::Kind::state_changed:
          changed = handshake_.on_state_changed(
              ev.old_state, ev.new_state, ev.message.empty() ? nullptr : ev.message.c_str());
          break;
        case DaemonEvent::Kind::param_changed:
          changed = handshake_.on_param_changed(ev.format);
          break;
        case DaemonEvent::Kind::destroy:
          changed = handshake_.on_destroy();
          break;
        case DaemonEvent::Kind::core_error:
          changed = handshake_.on_core_error(
              ev.error_code, ev.message.empty() ? nullptr : ev.message.c_str());
          break;
      }
      if (handshake_.is_failed()) {
        open_.store(false, std::memory_order_release);
      }
      if (changed && waiting_) {
        cv_.notify_all();
      }
    }
  }

  std::vector<DaemonEvent> script_;
  std::chrono::milliseconds timeout_;
  SimulatedPipeWireStats* stats_{};
  std::mutex mutex_;
  std::condition_variable cv_;
  std::thread daemon_thread_;
  PlaybackHandshake handshake_{};
  bool waiting_{false};
  bool stop_daemon_{false};
  std::atomic<bool> open_{false};
};

struct RecordingBackendStats {
  int created{0};
  int open_calls{0};
  std::string last_native_id;
};

class RecordingBackend final : public PlaybackBackend {
public:
  RecordingBackend(PlaybackBackendKind kind, bool succeed_open, RecordingBackendStats* stats)
      : kind_(kind), succeed_open_(succeed_open), stats_(stats) {
    if (stats_) ++stats_->created;
  }

  PlaybackBackendKind kind() const noexcept override { return kind_; }
  std::vector<PlaybackDevice> enumerate_devices() const override { return {}; }

  bool open(const std::string& native_id, std::uint32_t, std::uint16_t,
            std::size_t, std::string& error) override {
    if (stats_) {
      ++stats_->open_calls;
      stats_->last_native_id = native_id;
    }
    if (!succeed_open_) {
      error = "simulated fallback backend failure";
      open_ = false;
      return false;
    }
    open_ = true;
    error.clear();
    return true;
  }

  bool write(std::span<const float>) noexcept override { return open_; }
  bool pause() noexcept override { return open_; }
  bool resume() noexcept override { return open_; }
  void close() noexcept override { open_ = false; }
  bool is_open() const noexcept override { return open_; }

private:
  PlaybackBackendKind kind_;
  bool succeed_open_{true};
  RecordingBackendStats* stats_{};
  bool open_{false};
};
} // namespace

TEST_CASE("PipeWire PlaybackHandshake enforces format negotiation, readiness, failure override, and pause semantics") {
  PlaybackHandshake hs;
  CHECK(hs.status() == PlaybackHandshakeStatus::pending);

  // Reaching PAUSED without format negotiation must NOT mark the stream ready.
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::unconnected, PlaybackStreamState::connecting));
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::connecting, PlaybackStreamState::paused));
  CHECK(hs.status() == PlaybackHandshakeStatus::pending);
  CHECK_FALSE(hs.is_ready());

  // Valid format after PAUSED completes the handshake.
  CHECK(hs.on_param_changed(PlaybackFormatStatus::valid));
  CHECK(hs.is_ready());

  // Post-open STREAMING -> PAUSED (user pause) keeps the stream ready.
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::paused, PlaybackStreamState::streaming));
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::streaming, PlaybackStreamState::paused));
  CHECK(hs.is_ready());

  // Losing the sink after ready (e.g. before the waiting thread wakes) overrides ready with failed.
  CHECK(hs.on_state_changed(PlaybackStreamState::paused, PlaybackStreamState::unconnected));
  CHECK(hs.is_failed());
  CHECK_FALSE(hs.is_ready());
  CHECK_FALSE(hs.error().empty());

  // Failure is sticky: late valid format or STREAMING cannot resurrect a failed handshake.
  CHECK_FALSE(hs.on_param_changed(PlaybackFormatStatus::valid));
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::unconnected, PlaybackStreamState::streaming));
  CHECK(hs.is_failed());

  // Format-first ordering (valid format while CONNECTING, then PAUSED) becomes ready on PAUSED.
  hs.reset();
  CHECK_FALSE(hs.on_state_changed(PlaybackStreamState::unconnected, PlaybackStreamState::connecting));
  CHECK_FALSE(hs.on_param_changed(PlaybackFormatStatus::valid));
  CHECK(hs.status() == PlaybackHandshakeStatus::pending);
  CHECK(hs.on_state_changed(PlaybackStreamState::connecting, PlaybackStreamState::paused));
  CHECK(hs.is_ready());

  // Clearing format fails the stream.
  CHECK(hs.on_param_changed(PlaybackFormatStatus::cleared));
  CHECK(hs.is_failed());
  CHECK(hs.error().find("cleared") != std::string::npos);

  // EINTR during wait retries cleanly and succeeds when subsequent wake delivers readiness.
  hs.reset();
  bool waiting = false;
  int wait_calls = 0;
  const bool ok = run_playback_handshake(
      hs, waiting, std::chrono::milliseconds(100),
      [&]() -> int {
        hs.on_state_changed(PlaybackStreamState::unconnected, PlaybackStreamState::connecting);
        return 0;
      },
      [&]() -> int {
        ++wait_calls;
        if (wait_calls == 1) return -EINTR;
        hs.on_param_changed(PlaybackFormatStatus::valid);
        hs.on_state_changed(PlaybackStreamState::connecting, PlaybackStreamState::streaming);
        return 0;
      });
  CHECK(ok);
  CHECK_FALSE(waiting);
  CHECK(wait_calls == 2);
}

TEST_CASE("PipeWire open handshake falls back on auto-select when daemon rejects format, loses sink, or stalls") {
  auto run_auto_scenario = [&](std::vector<DaemonEvent> pw_script,
                               bool pulse_succeeds,
                               bool alsa_succeeds,
                               std::chrono::milliseconds timeout,
                               SimulatedPipeWireStats& pw_stats,
                               RecordingBackendStats& pulse_stats,
                               RecordingBackendStats& alsa_stats,
                               std::string& out_backend,
                               std::string& out_error) -> bool {
    beatglass::platform::linux_detail::LinuxPlaybackHooks hooks;
    hooks.available_backends = []() {
      return std::vector<PlaybackBackendKind>{
          PlaybackBackendKind::pipewire,
          PlaybackBackendKind::pulseaudio,
          PlaybackBackendKind::alsa,
      };
    };
    hooks.env_backend = []() -> std::optional<PlaybackBackendKind> { return std::nullopt; };
    hooks.enumerate_devices = [](PlaybackBackendKind) { return std::vector<PlaybackDevice>{}; };
    hooks.make_backend = [&](PlaybackBackendKind kind) -> std::unique_ptr<PlaybackBackend> {
      if (kind == PlaybackBackendKind::pipewire) {
        return std::make_unique<SimulatedPipeWireBackend>(pw_script, timeout, &pw_stats);
      }
      if (kind == PlaybackBackendKind::pulseaudio) {
        return std::make_unique<RecordingBackend>(kind, pulse_succeeds, &pulse_stats);
      }
      if (kind == PlaybackBackendKind::alsa) {
        return std::make_unique<RecordingBackend>(kind, alsa_succeeds, &alsa_stats);
      }
      return nullptr;
    };

    auto driver = beatglass::platform::linux_detail::make_linux_playback_driver(std::move(hooks));
    const bool ok = driver->open(-1, 48000, 2, 1024, out_error);
    out_backend = driver->backend_name();
    driver->close();
    return ok;
  };

  SECTION("(a1) incompatible format rejection tears down PipeWire and falls back to PulseAudio") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::param_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::connecting, PlaybackFormatStatus::incompatible, 0, "",
          std::chrono::milliseconds(5)}},
        true, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(err.empty());
    CHECK(pw.open_calls == 1);
    CHECK(pw.close_calls >= 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
    CHECK(pa.last_native_id.empty());
    CHECK(alsa.open_calls == 0);
  }

  SECTION("(a2) cleared/null format rejection tears down PipeWire and falls back to PulseAudio") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::param_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::connecting, PlaybackFormatStatus::cleared, 0, "",
          std::chrono::milliseconds(5)}},
        true, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
    CHECK(alsa.open_calls == 0);
  }

  SECTION("(a3) stream ERROR falls back through PulseAudio to ALSA when PulseAudio also fails") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::error, PlaybackFormatStatus::valid, 0, "format rejected",
          std::chrono::milliseconds(5)}},
        false, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "ALSA");
    CHECK(pw.open_calls == 1);
    CHECK(pa.open_calls == 1);
    CHECK(alsa.open_calls == 1);
    CHECK(alsa.last_native_id.empty());
  }

  SECTION("(b1) sink loss from CONNECTING -> UNCONNECTED falls back to PulseAudio") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::unconnected, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(5)}},
        true, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
  }

  SECTION("(b2) sink loss from PAUSED -> UNCONNECTED before format negotiation falls back to PulseAudio") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::state_changed, PlaybackStreamState::paused,
          PlaybackStreamState::unconnected, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)}},
        true, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
  }

  SECTION("(b3) stream destroy after PAUSED tears down PipeWire and falls back to PulseAudio") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::destroy, PlaybackStreamState::paused,
          PlaybackStreamState::unconnected, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)}},
        true, true, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
  }

  SECTION("(c) stalled daemon triggers bounded timeout and auto-selected driver falls back") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const auto started = std::chrono::steady_clock::now();
    const bool ok = run_auto_scenario(
        {}, true, true, std::chrono::milliseconds(40), pw, pa, alsa, backend, err);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started);
    REQUIRE(ok);
    CHECK(backend == "PulseAudio");
    CHECK(elapsed.count() >= 30);
    CHECK(elapsed.count() < 1000);
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.open_calls == 1);
  }

  SECTION("(e1) valid async negotiation (format then PAUSED) opens PipeWire promptly without fallback") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const auto started = std::chrono::steady_clock::now();
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::param_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::connecting, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(5)},
         {DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(5)}},
        true, true, std::chrono::milliseconds(500), pw, pa, alsa, backend, err);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started);
    REQUIRE(ok);
    CHECK(backend == "PipeWire");
    CHECK(err.empty());
    CHECK(elapsed.count() < 400);
    CHECK(pw.open_calls == 1);
    CHECK_FALSE(pw.saw_dont_reconnect);
    CHECK_FALSE(pw.saw_dont_fallback);
    CHECK(pa.created == 0);
    CHECK(alsa.created == 0);
  }

  SECTION("(e2) valid async negotiation (PAUSED then format then STREAMING) opens PipeWire promptly") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_auto_scenario(
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::param_changed, PlaybackStreamState::paused,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::state_changed, PlaybackStreamState::paused,
          PlaybackStreamState::streaming, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)}},
        true, true, std::chrono::milliseconds(500), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PipeWire");
    CHECK(pa.created == 0);
    CHECK(alsa.created == 0);
  }
}

TEST_CASE("Specifically requested PipeWire sink fails closed and NEVER falls back to PulseAudio or ALSA") {
  const std::vector<PlaybackDevice> devices{
      PlaybackDevice{0, PlaybackBackendKind::pipewire, "pw-serial-42", "USB DAC", true},
      PlaybackDevice{1, PlaybackBackendKind::pulseaudio, "alsa_output.dac", "USB DAC (PA)", false},
      PlaybackDevice{2, PlaybackBackendKind::alsa, "default", "ALSA Default", false},
  };

  auto run_explicit_device = [&](int device_id,
                                 std::vector<DaemonEvent> pw_script,
                                 std::optional<std::vector<PlaybackDevice>> snapshot,
                                 std::vector<PlaybackDevice> live_devices,
                                 std::chrono::milliseconds timeout,
                                 SimulatedPipeWireStats& pw_stats,
                                 RecordingBackendStats& pa_stats,
                                 RecordingBackendStats& alsa_stats,
                                 std::string& out_backend,
                                 std::string& out_error) -> bool {
    beatglass::platform::linux_detail::LinuxPlaybackHooks hooks;
    hooks.available_backends = []() {
      return std::vector<PlaybackBackendKind>{
          PlaybackBackendKind::pipewire,
          PlaybackBackendKind::pulseaudio,
          PlaybackBackendKind::alsa,
      };
    };
    hooks.env_backend = []() -> std::optional<PlaybackBackendKind> { return std::nullopt; };
    hooks.enumerate_devices = [live_devices](PlaybackBackendKind) { return live_devices; };
    hooks.make_backend = [&](PlaybackBackendKind kind) -> std::unique_ptr<PlaybackBackend> {
      if (kind == PlaybackBackendKind::pipewire) {
        return std::make_unique<SimulatedPipeWireBackend>(pw_script, timeout, &pw_stats);
      }
      if (kind == PlaybackBackendKind::pulseaudio) {
        return std::make_unique<RecordingBackend>(kind, true, &pa_stats);
      }
      if (kind == PlaybackBackendKind::alsa) {
        return std::make_unique<RecordingBackend>(kind, true, &alsa_stats);
      }
      return nullptr;
    };

    auto driver = beatglass::platform::linux_detail::make_linux_playback_driver(
        std::move(hooks), std::move(snapshot), std::nullopt);
    const bool ok = driver->open(device_id, 48000, 2, 1024, out_error);
    out_backend = driver->backend_name();
    CHECK(driver->is_open() == ok);
    driver->close();
    return ok;
  };

  SECTION("(d1) explicit PipeWire sink format rejection fails closed with zero fallback") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_explicit_device(
        0,
        {{DaemonEvent::Kind::param_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::connecting, PlaybackFormatStatus::incompatible, 0, "",
          std::chrono::milliseconds(5)}},
        devices, devices, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    CHECK_FALSE(ok);
    CHECK(backend.empty());
    CHECK(err.find("PipeWire") != std::string::npos);
    CHECK(pw.open_calls == 1);
    CHECK(pw.last_native_id == "pw-serial-42");
    CHECK(pw.saw_dont_reconnect);
    CHECK(pw.saw_dont_fallback);
    CHECK_FALSE(pw.open_after_teardown);
    CHECK(pa.created == 0);
    CHECK(pa.open_calls == 0);
    CHECK(alsa.created == 0);
    CHECK(alsa.open_calls == 0);
  }

  SECTION("(d2) explicit PipeWire sink loss after PAUSED fails closed with zero fallback") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_explicit_device(
        0,
        {{DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::paused, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::state_changed, PlaybackStreamState::paused,
          PlaybackStreamState::unconnected, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)}},
        devices, devices, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    CHECK_FALSE(ok);
    CHECK(backend.empty());
    CHECK_FALSE(err.empty());
    CHECK(pw.open_calls == 1);
    CHECK(pw.last_native_id == "pw-serial-42");
    CHECK(pa.created == 0);
    CHECK(alsa.created == 0);
  }

  SECTION("(d3) explicit PipeWire sink timeout fails closed with zero fallback") {
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_explicit_device(
        0, {}, devices, devices, std::chrono::milliseconds(40), pw, pa, alsa, backend, err);
    CHECK_FALSE(ok);
    CHECK(backend.empty());
    CHECK(err.find("Timed out") != std::string::npos);
    CHECK(pw.open_calls == 1);
    CHECK(pa.created == 0);
    CHECK(alsa.created == 0);
  }

  SECTION("(d4) snapshot-reidentified explicit sink succeeds when negotiation completes") {
    // Live list shifted IDs (new device inserted at id=0), snapshot id=0 still resolves pw-serial-42.
    const std::vector<PlaybackDevice> shifted_live{
        PlaybackDevice{0, PlaybackBackendKind::pipewire, "pw-serial-99", "Other Sink", false},
        PlaybackDevice{1, PlaybackBackendKind::pipewire, "pw-serial-42", "USB DAC", true},
        PlaybackDevice{2, PlaybackBackendKind::pulseaudio, "alsa_output.dac", "USB DAC (PA)", false},
    };
    SimulatedPipeWireStats pw;
    RecordingBackendStats pa, alsa;
    std::string backend, err;
    const bool ok = run_explicit_device(
        0,
        {{DaemonEvent::Kind::param_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::connecting, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)},
         {DaemonEvent::Kind::state_changed, PlaybackStreamState::connecting,
          PlaybackStreamState::streaming, PlaybackFormatStatus::valid, 0, "",
          std::chrono::milliseconds(3)}},
        devices, shifted_live, std::chrono::milliseconds(200), pw, pa, alsa, backend, err);
    REQUIRE(ok);
    CHECK(backend == "PipeWire");
    CHECK(err.empty());
    CHECK(pw.open_calls == 1);
    CHECK(pw.last_native_id == "pw-serial-42");
    CHECK(pw.saw_dont_reconnect);
    CHECK(pw.saw_dont_fallback);
    CHECK(pa.created == 0);
    CHECK(alsa.created == 0);
  }
}

TEST_CASE("Explicit BEATGLASS_AUDIO_BACKEND=pipewire fails closed without falling back to PulseAudio or ALSA") {
  SimulatedPipeWireStats pw;
  RecordingBackendStats pa, alsa;
  beatglass::platform::linux_detail::LinuxPlaybackHooks hooks;
  hooks.available_backends = []() {
    return std::vector<PlaybackBackendKind>{
        PlaybackBackendKind::pipewire,
        PlaybackBackendKind::pulseaudio,
        PlaybackBackendKind::alsa,
    };
  };
  hooks.env_backend = []() -> std::optional<PlaybackBackendKind> {
    return PlaybackBackendKind::pipewire;
  };
  hooks.enumerate_devices = [](PlaybackBackendKind) { return std::vector<PlaybackDevice>{}; };
  hooks.make_backend = [&](PlaybackBackendKind kind) -> std::unique_ptr<PlaybackBackend> {
    if (kind == PlaybackBackendKind::pipewire) {
      return std::make_unique<SimulatedPipeWireBackend>(
          std::vector<DaemonEvent>{{DaemonEvent::Kind::param_changed,
                                    PlaybackStreamState::connecting,
                                    PlaybackStreamState::connecting,
                                    PlaybackFormatStatus::incompatible, 0, "",
                                    std::chrono::milliseconds(5)}},
          std::chrono::milliseconds(200), &pw);
    }
    if (kind == PlaybackBackendKind::pulseaudio) {
      return std::make_unique<RecordingBackend>(kind, true, &pa);
    }
    if (kind == PlaybackBackendKind::alsa) {
      return std::make_unique<RecordingBackend>(kind, true, &alsa);
    }
    return nullptr;
  };

  auto driver = beatglass::platform::linux_detail::make_linux_playback_driver(std::move(hooks));
  std::string err;
  CHECK_FALSE(driver->open(-1, 48000, 2, 1024, err));
  CHECK(driver->backend_name().empty());
  CHECK(err.find("PipeWire") != std::string::npos);
  CHECK(pw.open_calls == 1);
  CHECK(pa.created == 0);
  CHECK(alsa.created == 0);
}

TEST_CASE("PipeWirePlaybackBackend fails closed on a nonexistent requested sink ID") {
  auto backend = beatglass::linux_audio::make_pipewire_playback_backend();
  if (!backend) {
    SUCCEED("PipeWire playback backend not compiled into this build");
    return;
  }
  std::string err;
  const auto started = std::chrono::steady_clock::now();
  const bool opened =
      backend->open("beatglass-nonexistent-sink-id-999999", 48000, 2, 1024, err);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - started);
  INFO("PipeWire nonexistent sink open error=\"" << err << "\" elapsed_ms=" << elapsed.count());
  CHECK_FALSE(opened);
  CHECK_FALSE(backend->is_open());
  CHECK_FALSE(err.empty());
  CHECK(elapsed < std::chrono::seconds(5));
  backend->close();
}
