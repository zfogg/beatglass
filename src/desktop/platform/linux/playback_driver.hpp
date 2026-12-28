#pragma once
#include "beatglass/capture/linux_playback.hpp"
#include "platform/audio_backends.hpp"
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace beatglass::platform::linux_detail {
/** Injectable Linux playback backend factory and device enumeration hooks for testing
 * ``LinuxPlaybackDriver`` fallback and explicit-device selection policies without a live daemon. */
struct LinuxPlaybackHooks {
  /** Return ordered candidate backends for auto-selection (default: PipeWire -> PulseAudio -> ALSA). */
  std::function<std::vector<beatglass::linux_audio::PlaybackBackendKind>()> available_backends;
  /** Instantiate a playback backend for ``kind``, or return null if unavailable. */
  std::function<std::unique_ptr<beatglass::linux_audio::PlaybackBackend>(
      beatglass::linux_audio::PlaybackBackendKind)>
      make_backend;
  /** Enumerate live playback devices for ``preferred`` (or all backends when ``auto_select``). */
  std::function<std::vector<beatglass::linux_audio::PlaybackDevice>(
      beatglass::linux_audio::PlaybackBackendKind)>
      enumerate_devices;
  /** Optional override for ``BEATGLASS_AUDIO_BACKEND`` selection; nullopt means auto-select. */
  std::function<std::optional<beatglass::linux_audio::PlaybackBackendKind>()> env_backend;
};

/** Create a ``LinuxPlaybackDriver`` backed by custom ``hooks`` and an optional pre-populated
 * device snapshot. Production code should call ``beatglass::platform::make_playback_driver()``. */
std::unique_ptr<PlaybackDriver> make_linux_playback_driver(
    LinuxPlaybackHooks hooks,
    std::optional<std::vector<beatglass::linux_audio::PlaybackDevice>> initial_snapshot =
        std::nullopt,
    std::optional<beatglass::linux_audio::PlaybackBackendKind> snapshot_filter = std::nullopt);
} // namespace beatglass::platform::linux_detail
