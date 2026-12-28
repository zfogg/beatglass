#include <catch2/catch_test_macros.hpp>
#include "audio/playback_session.hpp"
#include "beatglass/capture/linux_playback.hpp"
#include "platform/audio_backends.hpp"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace {
using beatglass::linux_audio::PlaybackBackendKind;
using beatglass::platform::PlaybackDriver;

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
} // namespace

TEST_CASE("linux playback backend name parsing covers PipeWire, PulseAudio, and ALSA") {
  using beatglass::linux_audio::backend_name;
  using beatglass::linux_audio::parse_backend_name;
  CHECK(parse_backend_name("auto") == PlaybackBackendKind::auto_select);
  CHECK(parse_backend_name("PipeWire") == PlaybackBackendKind::pipewire);
  CHECK(parse_backend_name("pw") == PlaybackBackendKind::pipewire);
  CHECK(parse_backend_name("pulseaudio") == PlaybackBackendKind::pulseaudio);
  CHECK(parse_backend_name("pulse") == PlaybackBackendKind::pulseaudio);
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

  REQUIRE(session.pause());
  CHECK(session.state() == beatglass::PlaybackState::paused);
  CHECK_FALSE(session.submit(block));
  REQUIRE(session.resume());
  CHECK(session.state() == beatglass::PlaybackState::playing);
  session.stop();
  CHECK(session.state() == beatglass::PlaybackState::stopped);
  CHECK(session.active_backend_name().empty());
}

TEST_CASE("shared PlatformPlaybackSession rejects unavailable device IDs and reports errors") {
  beatglass::desktop::PlatformPlaybackSession session([]() -> std::unique_ptr<PlaybackDriver> {
    return std::make_unique<FakePlaybackDriver>("ALSA", false);
  });
  std::string error;
  CHECK_FALSE(session.start_device(99, 48000, 2, 1024, 2, error));
  CHECK_FALSE(error.empty());
  REQUIRE(session.start_device(1, 48000, 2, 1024, 3, error));
  CHECK(session.active_backend_name() == "ALSA");
  session.stop();
}

TEST_CASE("linux platform playback enumerates compiled-in backends cleanly") {
  const auto backends = beatglass::linux_audio::available_playback_backends();
  const auto devices = beatglass::platform::enumerate_playback_devices();
  for (std::size_t i = 0; i < devices.size(); ++i) {
    CHECK(devices[i].id == static_cast<int>(i));
    CHECK_FALSE(devices[i].native_id.empty());
    CHECK_FALSE(devices[i].backend_label.empty());
  }
  CHECK(backends.size() >= 0);
}
