#include <catch2/catch_test_macros.hpp>
#include "audio/playback_session.hpp"
#include "beatglass/capture/linux_playback.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include "platform/audio_backends.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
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
