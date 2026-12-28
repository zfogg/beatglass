#pragma once
#include "beatglass/capture/playback_pcm_queue.hpp"
#include "beatglass/core/audio.hpp"
#include "beatglass/core/playback_session.hpp"
#include "platform/audio_backends.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace beatglass::desktop {
/** Shared desktop playback coordinator across all OSes.
 * Pairs the core ``PlaybackSession`` state machine and bounded ``PlaybackPcmQueue``
 * with the OS-specific ``beatglass::platform::PlaybackDriver`` linked by CMake. */
class PlatformPlaybackSession final {
public:
  using DriverFactory = std::function<std::unique_ptr<beatglass::platform::PlaybackDriver>()>;

  /** Construct using the link-time OS playback driver factory, or inject a test double. */
  explicit PlatformPlaybackSession(DriverFactory driver_factory = {});
  ~PlatformPlaybackSession();

  /** Return the active driver name (e.g. "PipeWire", "PulseAudio", "ALSA", "waveOut"), or empty when closed. */
  std::string active_backend_name() const;
  /** Open the OS default device and start a stopped session under coordinator ``epoch``. */
  bool start(std::uint32_t rate, std::uint16_t channels, std::size_t max_samples,
             std::uint64_t epoch, std::string& error);
  /** Open an explicit enumerated device ID (``device_id < 0`` selects OS default). */
  bool start_device(int device_id, std::uint32_t rate, std::uint16_t channels,
                    std::size_t max_samples, std::uint64_t epoch, std::string& error);
  /** Pause playback while keeping the native stream open when supported. */
  bool pause() noexcept;
  /** Resume a paused session without reopening the device. */
  bool resume() noexcept;
  /** Stop playback, drain queued PCM, and close the native driver. */
  void stop() noexcept;
  /** Queue decoded PCM only while actively playing. */
  bool submit(const AudioBlock& block) noexcept;
  /** Render one queued PCM block into the open OS driver. */
  bool render(std::span<float> storage) noexcept;
  /** Return the core playback state. */
  PlaybackState state() const noexcept { return session_.state(); }

private:
  DriverFactory driver_factory_;
  PlaybackSession session_;
  std::unique_ptr<beatglass::platform::PlaybackDriver> driver_;
  PlaybackPcmQueue queue_{4, 4096};
};
} // namespace beatglass::desktop
