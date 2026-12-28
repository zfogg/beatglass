#include "platform/audio_backends.hpp"
#include "platform/windows_waveout_devices.hpp"
#include "platform/windows_waveout_playback.hpp"

namespace beatglass::platform {
namespace {
class WaveOutPlaybackDriver final : public PlaybackDriver {
public:
  ~WaveOutPlaybackDriver() override { close(); }

  std::string backend_name() const override { return output_.running() ? "waveOut" : std::string{}; }

  bool open(int device_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    if (device_id >= 0) {
      return output_.open_device(static_cast<UINT>(device_id), rate, channels, max_samples, error);
    }
    return output_.open(rate, channels, max_samples, error);
  }

  bool write(std::span<const float> samples) noexcept override { return output_.submit(samples); }
  bool pause() noexcept override { return output_.pause(); }
  bool resume() noexcept override { return output_.resume(); }
  void close() noexcept override { output_.stop(); }
  bool is_open() const noexcept override { return output_.running(); }

private:
  beatglass::windows::WaveOutPlayback output_;
};
} // namespace

std::vector<PlaybackDeviceInfo> enumerate_playback_devices() {
  std::vector<PlaybackDeviceInfo> out;
  const auto devices = beatglass::windows::enumerate_waveout_devices();
  if (!devices.empty()) {
    out.reserve(devices.size() + 1);
    out.push_back(PlaybackDeviceInfo{
        -1,
        "waveOut",
        "WAVE_MAPPER",
        "Default output",
        true,
    });
  }
  for (const auto& dev : devices) {
    out.push_back(PlaybackDeviceInfo{
        static_cast<int>(dev.id),
        "waveOut",
        std::to_string(dev.id),
        dev.name,
        false,
    });
  }
  return out;
}

std::unique_ptr<PlaybackDriver> make_playback_driver() {
  return std::make_unique<WaveOutPlaybackDriver>();
}
} // namespace beatglass::platform
