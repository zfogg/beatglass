#pragma once
#include "beatglass/capture/linux_playback.hpp"
#include "beatglass/capture/playback_pcm_queue.hpp"
#include "beatglass/core/audio.hpp"
#include "beatglass/core/playback_session.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace beatglass::linux_platform {
/** Coordinates PlaybackSession state with Linux native audio backends (PipeWire, PulseAudio, ALSA). */
class LinuxPlaybackSession final {
public:
  using BackendFactory =
      std::function<std::unique_ptr<beatglass::linux_audio::PlaybackBackend>(
          beatglass::linux_audio::PlaybackBackendKind)>;
  using DeviceEnumerator =
      std::function<std::vector<beatglass::linux_audio::PlaybackDevice>(
          beatglass::linux_audio::PlaybackBackendKind)>;

  /** Construct with the default Linux backend factory and enumerator, or inject test seams. */
  explicit LinuxPlaybackSession(BackendFactory factory = {}, DeviceEnumerator enumerator = {});
  ~LinuxPlaybackSession();

  /** Select a preferred backend (`auto_select` tries PipeWire -> PulseAudio -> ALSA). */
  void set_preferred_backend(beatglass::linux_audio::PlaybackBackendKind preferred) noexcept;
  /** Return the configured backend preference. */
  beatglass::linux_audio::PlaybackBackendKind preferred_backend() const noexcept { return preferred_; }
  /** Return the active open backend kind, or `auto_select` while closed. */
  beatglass::linux_audio::PlaybackBackendKind active_backend() const noexcept;
  /** Enumerate output devices across available Linux backends on the control thread. */
  std::vector<beatglass::linux_audio::PlaybackDevice> enumerate_devices() const;

  /** Open default output and start a stopped session using a coordinator epoch. */
  bool start(std::uint32_t rate, std::uint16_t channels, std::size_t max_samples,
             std::uint64_t epoch, std::string& error);
  /** Start on an explicit enumerated device ID (`device_id < 0` selects backend default). */
  bool start_device(int device_id, std::uint32_t rate, std::uint16_t channels,
                    std::size_t max_samples, std::uint64_t epoch, std::string& error);
  /** Pause playback while keeping the native stream open when supported. */
  bool pause() noexcept;
  /** Resume a paused native session without reopening the device. */
  bool resume() noexcept;
  /** Stop and close native output; safe to call repeatedly. */
  void stop() noexcept;
  /** Queue decoded PCM only while the session is playing. */
  bool submit(const AudioBlock& block) noexcept;
  /** Render one queued block to the open native output backend. */
  bool render(std::span<float> storage) noexcept;
  /** Return the core playback session state. */
  PlaybackState state() const noexcept { return session_.state(); }

private:
  bool open_with_fallback(const std::string& native_id,
                          beatglass::linux_audio::PlaybackBackendKind explicit_kind,
                          std::uint32_t rate, std::uint16_t channels,
                          std::size_t max_samples, std::string& error);

  BackendFactory factory_;
  DeviceEnumerator enumerator_;
  beatglass::linux_audio::PlaybackBackendKind preferred_{
      beatglass::linux_audio::PlaybackBackendKind::auto_select};
  PlaybackSession session_;
  std::unique_ptr<beatglass::linux_audio::PlaybackBackend> output_;
  PlaybackPcmQueue queue_{4, 4096};
};
} // namespace beatglass::linux_platform
