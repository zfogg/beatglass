#pragma once
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace beatglass::pipewire {
/** Private, provisional PipeWire object identity; serials are server-session scoped. */
struct Sink {
  std::string serial, name, description;
  /** Preferred or detected sink sample rate in Hz (defaults to 48000 when unreported). */
  std::uint32_t sample_rate{48000};
  /** Preferred or detected sink channel count (defaults to 2 when unreported). */
  std::uint32_t channels{2};
  /** True when PipeWire default metadata identifies this sink as the system default output. */
  bool is_default{false};
};

/** A snapshot or a nonempty diagnostic; an error never carries partial sinks.
 * ``error_code`` preserves the native PipeWire result for permission/recovery
 * policy while ``error`` remains suitable for operator-facing diagnostics. */
struct Discovery {
  std::vector<Sink> sinks;
  int error_code{};
  std::string error;
  /** True when the control thread can retry discovery after recovery. */
  bool retryable() const noexcept {
    return error_code == -EACCES || error_code == -ECONNREFUSED ||
           error_code == -ETIMEDOUT || error_code == -EPIPE;
  }
};

/** Parse WirePlumber/PipeWire default-sink metadata JSON (``{"name":"..."}``) into a node name. */
std::optional<std::string> parse_default_sink_metadata(const char* value);

/** Re-identify a previously selected sink across discovery snapshots or daemon restarts.
 * Matches exact ``serial`` first; if absent, falls back only to a unique ``name`` match and
 * never silently selects a different sink or input source. */
const Sink* find_reidentified_sink(const std::vector<Sink>& sinks,
                                   const std::string& last_serial,
                                   const std::string& last_name) noexcept;

/** Internal registry accumulator. Own and mutate on one control thread only. */
class RegistrySnapshot {
public:
  /** Accept an addressable Audio/Sink node; properties may be null. */
  void add(std::uint32_t id, const char* type, const char* media_class, const char* serial,
           const char* name, const char* description,
           const char* rate = nullptr, const char* channels = nullptr);
  /** Remove a disappeared registry global. */
  void remove(std::uint32_t id);
  /** Record the default sink node name reported by PipeWire default metadata. */
  void set_default_sink_name(std::string name);
  /** Return the currently tracked default sink node name, if any. */
  const std::string& default_sink_name() const noexcept { return default_sink_name_; }
  /** Copy the current snapshot on its owning control thread. */
  std::vector<Sink> sinks() const;
private:
  std::map<std::uint32_t, Sink> nodes_;
  std::string default_sink_name_;
};

/**
 * Enumerate sinks on the calling control thread, up to timeout.
 * Success may be empty; errors include connection failures and timeouts.
 * The serial is valid only during the current PipeWire server session.
 * This provisional internal interface is not an installed API.
 */
Discovery discover_sinks(std::chrono::milliseconds timeout);

/** Live PipeWire registry hotplug watcher running on a dedicated PipeWire thread loop.
 * Invokes the registered callback whenever an Audio/Sink is added/removed or the
 * default-sink metadata changes. Control threads own start/stop lifetime. */
class RegistryWatcher {
public:
  RegistryWatcher();
  ~RegistryWatcher();
  RegistryWatcher(const RegistryWatcher&) = delete;
  RegistryWatcher& operator=(const RegistryWatcher&) = delete;
  /** Start watching PipeWire registry changes; invokes ``on_change`` on the PipeWire loop thread. */
  bool start(std::function<void()> on_change);
  /** Stop watching and join the PipeWire thread loop; safe to call repeatedly. */
  void stop() noexcept;
  /** True while the watcher loop is connected and active. */
  bool running() const noexcept;
private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

namespace detail {
/** Increment the process-wide PipeWire runtime reference count, calling ``pw_init`` on 0 -> 1. */
void acquire_runtime() noexcept;
/** Decrement the process-wide PipeWire runtime reference count, calling ``pw_deinit`` on 1 -> 0. */
void release_runtime() noexcept;
/** RAII guard holding one process-wide PipeWire runtime reference. */
class RuntimeGuard {
public:
  RuntimeGuard() noexcept { acquire_runtime(); }
  ~RuntimeGuard() noexcept { release_runtime(); }
  RuntimeGuard(const RuntimeGuard&) = delete;
  RuntimeGuard& operator=(const RuntimeGuard&) = delete;
};
} // namespace detail
} // namespace beatglass::pipewire
