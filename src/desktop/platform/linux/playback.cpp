#include "platform/audio_backends.hpp"
#include "beatglass/capture/linux_playback.hpp"

namespace beatglass::platform {
namespace {
class LinuxPlaybackDriver final : public PlaybackDriver {
public:
  ~LinuxPlaybackDriver() override { close(); }

  std::string backend_name() const override {
    return backend_ && backend_->is_open()
               ? std::string(beatglass::linux_audio::backend_name(backend_->kind()))
               : std::string{};
  }

  bool open(int device_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    using Kind = beatglass::linux_audio::PlaybackBackendKind;
    std::string native_id;
    std::vector<Kind> candidates = {Kind::pipewire, Kind::pulseaudio, Kind::alsa};

    if (device_id >= 0) {
      const auto devices = beatglass::linux_audio::enumerate_linux_playback_devices();
      bool found = false;
      for (const auto& dev : devices) {
        if (dev.id == device_id) {
          native_id = dev.native_id;
          candidates = {dev.backend};
          found = true;
          break;
        }
      }
      if (!found) {
        error = "Selected Linux playback device is no longer available";
        return false;
      }
    }

    std::string last_error;
    for (const auto kind : candidates) {
      auto candidate = beatglass::linux_audio::make_playback_backend(kind);
      if (!candidate) continue;
      std::string err;
      if (candidate->open(native_id, rate, channels, max_samples, err)) {
        backend_ = std::move(candidate);
        error.clear();
        return true;
      }
      if (!err.empty()) {
        if (!last_error.empty()) last_error += "; ";
        last_error += std::string(beatglass::linux_audio::backend_name(kind)) + ": " + err;
      }
    }
    error = last_error.empty() ? "No Linux audio playback backend is available" : last_error;
    return false;
  }

  bool write(std::span<const float> samples) noexcept override {
    return backend_ && backend_->write(samples);
  }

  bool pause() noexcept override { return backend_ && backend_->pause(); }
  bool resume() noexcept override { return backend_ && backend_->resume(); }
  void close() noexcept override {
    if (backend_) {
      backend_->close();
      backend_.reset();
    }
  }
  bool is_open() const noexcept override { return backend_ && backend_->is_open(); }

private:
  std::unique_ptr<beatglass::linux_audio::PlaybackBackend> backend_;
};
} // namespace

std::vector<PlaybackDeviceInfo> enumerate_playback_devices() {
  std::vector<PlaybackDeviceInfo> out;
  const auto devices = beatglass::linux_audio::enumerate_linux_playback_devices();
  out.reserve(devices.size());
  for (const auto& dev : devices) {
    out.push_back(PlaybackDeviceInfo{
        dev.id,
        beatglass::linux_audio::backend_name(dev.backend),
        dev.native_id,
        dev.name,
        dev.is_default,
    });
  }
  return out;
}

std::unique_ptr<PlaybackDriver> make_playback_driver() {
  return std::make_unique<LinuxPlaybackDriver>();
}
} // namespace beatglass::platform
