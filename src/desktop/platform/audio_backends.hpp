#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beatglass::platform {
/** One OS-discovered audio output endpoint suitable for system-output monitoring. */
struct EndpointInfo {
  std::string id;
  std::string name;
  std::string persistent_name;
  std::uint32_t sample_rate{48000};
  std::uint32_t channels{2};
  bool is_default{false};
};

/** Snapshot of output endpoints or a diagnostic error (never partial endpoints on error). */
struct EndpointSnapshot {
  std::vector<EndpointInfo> endpoints;
  int error_code{};
  std::string error;
};

/** Re-identify a previously selected endpoint across snapshots or audio-server restarts.
 * Matches exact ``last_id`` first, then falls back only to a unique ``last_persistent_name``
 * match; never silently selects a different sink or input device. */
inline const EndpointInfo* find_reidentified_endpoint(
    const std::vector<EndpointInfo>& endpoints,
    const std::string& last_id,
    const std::string& last_persistent_name) noexcept {
  if (!last_id.empty()) {
    for (const auto& ep : endpoints) {
      if (ep.id == last_id) return &ep;
    }
  }
  if (!last_persistent_name.empty()) {
    const EndpointInfo* matched = nullptr;
    for (const auto& ep : endpoints) {
      if (ep.persistent_name == last_persistent_name) {
        if (matched != nullptr) return nullptr;
        matched = &ep;
      }
    }
    return matched;
  }
  return nullptr;
}

/** Control-thread hotplug watcher for OS audio output endpoint changes. */
class EndpointWatcher {
public:
  virtual ~EndpointWatcher() = default;
  /** Start watching endpoint additions, removals, and default-output changes. */
  virtual bool start(std::function<void()> on_change) = 0;
  /** Stop watching and join any background thread; safe to call repeatedly. */
  virtual void stop() noexcept = 0;
  /** True while actively watching for endpoint changes. */
  virtual bool running() const noexcept = 0;
};

/** Owned bounded PCM block popped from an OS capture backend on the worker thread. */
struct CapturedPcmBlock {
  static constexpr std::size_t max_samples = 8192;
  std::uint64_t epoch{};
  std::uint64_t first_frame{};
  std::uint64_t host_time_ns{};
  std::uint32_t sample_rate{};
  std::uint32_t channels{};
  std::uint32_t sample_count{};
  bool host_time_valid{false};
  bool discontinuity{false};
  float samples[max_samples]{};
};

/** Control-thread status snapshot for an active OS loopback/monitor capture backend. */
struct CaptureStatus {
  bool active{false};
  bool needs_restart{false};
  bool discontinuity{false};
  bool overflowed{false};
  int error_code{0};
  bool requires_reacquisition() const noexcept {
    return !active || needs_restart || discontinuity || overflowed || error_code != 0;
  }
};

/** Per-OS system-output capture backend interface (WASAPI, PipeWire, Core Audio). */
class CaptureBackend {
public:
  virtual ~CaptureBackend() = default;
  /** Discover addressable system output endpoints within ``timeout``. */
  virtual EndpointSnapshot enumerate(std::chrono::milliseconds timeout) = 0;
  /** Start monitoring ``endpoint_id`` under coordinator-issued ``epoch``. */
  virtual bool start(const std::string& endpoint_id, std::uint64_t epoch,
                     std::uint32_t sample_rate, std::uint32_t channels) = 0;
  /** Pop the next bounded PCM block belonging to the currently active epoch. */
  virtual bool pop(CapturedPcmBlock& out) noexcept = 0;
  /** Poll and consume lifecycle/error status on the worker thread. */
  virtual CaptureStatus poll_status() noexcept = 0;
  /** Stop and quiesce capture; safe to call repeatedly. */
  virtual void stop() noexcept = 0;
};

/** One enumerated native playback output device. */
struct PlaybackDeviceInfo {
  int id{};
  std::string backend_label;
  std::string native_id;
  std::string name;
  bool is_default{false};
};

/** Per-OS native audio playback output driver interface (waveOut, PipeWire/Pulse/ALSA, AudioToolbox). */
class PlaybackDriver {
public:
  virtual ~PlaybackDriver() = default;
  /** Human-readable backend identifier (e.g. "PipeWire", "PulseAudio", "ALSA", "waveOut"). */
  virtual std::string backend_name() const = 0;
  /** Open interleaved float32 playback on ``device_id`` (``< 0`` selects OS default). */
  virtual bool open(int device_id, std::uint32_t rate, std::uint16_t channels,
                    std::size_t max_samples, std::string& error) = 0;
  /** Write complete interleaved float32 frames to the open output device. */
  virtual bool write(std::span<const float> samples) noexcept = 0;
  /** Pause playback without closing the device when supported. */
  virtual bool pause() noexcept = 0;
  /** Resume a paused device without reopening. */
  virtual bool resume() noexcept = 0;
  /** Stop and close the native device; safe to call repeatedly. */
  virtual void close() noexcept = 0;
  /** True while the native playback device is open. */
  virtual bool is_open() const noexcept = 0;
};

/** Discover output endpoints using the active OS backend (compiled per-OS by CMake). */
EndpointSnapshot discover_endpoints(std::chrono::milliseconds timeout = std::chrono::milliseconds(500));
/** Create an OS endpoint hotplug watcher, or null when live watching is unsupported. */
std::unique_ptr<EndpointWatcher> make_endpoint_watcher();
/** Create the OS system-output capture backend, or null when capture is unavailable. */
std::unique_ptr<CaptureBackend> make_capture_backend();
/** Enumerate native playback devices for the active OS. */
std::vector<PlaybackDeviceInfo> enumerate_playback_devices();
/** Create the OS native playback driver, or null when native playback is unavailable. */
std::unique_ptr<PlaybackDriver> make_playback_driver();
} // namespace beatglass::platform
