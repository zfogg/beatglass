#pragma once

#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include "beatglass/capture/coreaudio_fifo_internal.hpp"
#include <chrono>
#include <cstdint>
#include <memory>
#include <span>
#include <atomic>
#include <string>
#include <optional>

namespace beatglass::pipewire {
struct MonitorFormat {
  std::uint32_t sample_rate{};
  std::uint32_t channels{};
};
struct MonitorStatus {
  bool active{};
  bool needs_restart{};
  bool discontinuity{};
  bool overflowed{};
  int error_code{};
  std::string serial;
  std::optional<MonitorFormat> format;
  std::uint64_t epoch{};
  /** True only for a nonzero epoch that remains active. */
  bool accepts_epoch(std::uint64_t candidate) const noexcept {
    return active && candidate != 0 && candidate == epoch;
  }
  /** True when the consumer must reacquire before publishing more audio. */
  bool requires_reacquisition() const noexcept {
    return !active || needs_restart || discontinuity || overflowed;
  }
  /** True when the native stream reported an error for this snapshot. */
  bool has_error() const noexcept { return error_code != 0; }
  /** True when this snapshot crossed a stream boundary. */
  bool has_boundary() const noexcept { return discontinuity || overflowed || needs_restart; }
  /** True when this snapshot is safe for downstream audio publication. */
  bool usable() const noexcept { return active && !requires_reacquisition() && !has_error(); }
  /** True when a negotiated nonzero capture format is present. */
  bool has_format() const noexcept {
    return format && format->sample_rate != 0 && format->channels != 0;
  }
  /** True when the selected sink identity is present in this snapshot. */
  bool has_serial() const noexcept { return !serial.empty(); }
  /** True when identity and negotiated format are both available. */
  bool has_context() const noexcept { return has_serial() && has_format(); }
  /** True when the negotiated format equals the requested dimensions. */
  bool format_matches(std::uint32_t sample_rate, std::uint32_t channels) const noexcept {
    return format && format->sample_rate == sample_rate && format->channels == channels;
  }
  /** True when the selected sink identity equals the expected serial. */
  bool serial_matches(const std::string& expected) const noexcept { return !expected.empty() && serial == expected; }
  /** True when this snapshot carries the expected nonzero capture epoch. */
  bool epoch_matches(std::uint64_t expected) const noexcept { return expected != 0 && epoch == expected; }
  /** True when this snapshot carries any valid nonzero capture epoch. */
  bool has_epoch() const noexcept { return epoch != 0; }
  /** True when identity, format, and epoch form a usable status snapshot. */
  bool is_consistent() const noexcept { return has_context() && has_epoch() && !requires_reacquisition(); }
  /** True when this snapshot can authorize downstream publication. */
  bool can_publish() const noexcept { return is_consistent() && !has_error(); }
};
/** Control-thread lifecycle for a future PipeWire output-monitor stream.
 * Implementations own the PipeWire stream and never expose callback memory;
 * capture callbacks copy bounded PCM into caller-owned storage. A source
 * switch, disconnect, format change, or overflow must publish discontinuity
 * and require a fresh nonzero epoch before data is accepted.
 */
class MonitorBackend {
public:
  virtual ~MonitorBackend() = default;
  /** Enumerate output sinks with a bounded control-thread timeout. */
  virtual Discovery enumerate(std::chrono::milliseconds timeout) = 0;
  /** Select a sink and begin a fresh epoch; false leaves status observable. */
  virtual bool start(const std::string& serial, std::uint64_t epoch) = 0;
  /** Start a stream after the negotiated native format is known. */
  virtual bool start_stream(const std::string& serial, std::uint64_t epoch,
                            std::uint32_t sample_rate, std::uint32_t channels) = 0;
  /** Replace the selected stream at a source boundary with a fresh epoch. */
  virtual bool reacquire(const std::string& serial, std::uint64_t epoch,
                         std::uint32_t sample_rate, std::uint32_t channels) = 0;
  /** Restart the selected stream with a fresh epoch and negotiated format. */
  virtual bool restart_stream(std::uint64_t epoch, std::uint32_t sample_rate,
                              std::uint32_t channels) = 0;
  /** Return the currently selected sink serial, or an empty value when stopped. */
  virtual std::string selected_serial() const = 0;
  /** Return the negotiated format for the selected stream, if active. */
  virtual std::optional<MonitorFormat> selected_format() const noexcept = 0;
  /** Return the epoch currently owned by the selected session, or zero when stopped. */
  virtual std::uint64_t selected_epoch() const noexcept = 0;
  /** Return whether the selected stream is currently accepting callback data. */
  virtual bool selected_active() const noexcept = 0;
  /** Return whether a block tagged with epoch belongs to the selected stream. */
  virtual bool accepts_epoch(std::uint64_t epoch) const noexcept = 0;
  /** Pop one bounded block on the control thread after start_stream succeeds. */
  virtual bool pop(coreaudio::CaptureBlock& block) noexcept = 0;
  /** Pop only a block belonging to the currently active epoch. */
  virtual bool pop_current(coreaudio::CaptureBlock& block) noexcept = 0;
  virtual MonitorStatus poll_status() noexcept = 0;
  /** Stop and quiesce the stream; safe to call repeatedly. */
  virtual bool stop() noexcept = 0;
  /** Release the selected session and negotiated format on the control thread. */
  virtual void reset() noexcept = 0;
};
/** Bounded callback handoff used by a PipeWire stream adapter. The callback only calls push; control code calls pop/stop. */
class MonitorStream {
public:
  MonitorStream(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels) noexcept;
  /** Copy one callback block into preallocated storage; false records overflow/discontinuity. */
  bool push(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
            bool discontinuity, double source_sample_time, bool sample_time_valid) noexcept;
  /** Native pw_stream process callback seam; marks a discontinuity before the next block when requested. */
  bool on_process(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
                  double source_sample_time, bool sample_time_valid) noexcept;
  /** Native state/error callback seam; closes callback admission until control-thread restart. */
  void on_error(int error_code) noexcept;
  /** Read the last native callback error code on the control thread; zero means none. */
  int error_code() const noexcept;
  /** Consume and clear the last callback error on the control thread. */
  int take_error() noexcept;
  /**
   * Consume and clear the pending runtime discontinuity marker on the control thread.
   * Does not fire for the initial pre-first-push epoch boundary carried on the first
   * pushed ``CaptureBlock``.
   */
  bool take_discontinuity() noexcept;
  /** Control-thread predicate: a callback error or stop requires a fresh restart epoch. */
  bool needs_restart() const noexcept;
  /** Control-thread restart boundary: replace the FIFO with a fresh epoch and format. */
  bool restart(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels);
  /** Pop the next bounded block on the control thread. */
  bool pop(coreaudio::CaptureBlock& block) noexcept;
  /** Pop and admit only a block from the active session epoch. */
  bool pop_current(coreaudio::CaptureBlock& block) noexcept;
  /** Stop accepting callback data and expose overflow state. */
  void stop() noexcept;
  /** Return whether the underlying ``CaptureFifo`` has latched frame-position exhaustion. */
  bool overflowed() const noexcept;
  /**
   * Return the cumulative count of complete frames rejected by the underlying
   * ``CaptureFifo`` in the current epoch, or ``0`` when no FIFO is installed.
   * Safe to read from the control thread without locking.
   */
  std::uint64_t dropped_frames() const noexcept;
private:
  friend struct MonitorStreamTestAccess;
  std::unique_ptr<coreaudio::CaptureFifo> fifo_;
  std::atomic<bool> stopped_{false};
  std::atomic<bool> discontinuity_pending_{false};
  std::atomic<bool> status_discontinuity_{false};
  std::atomic<int> error_code_{0};
};
/** Control-thread owner for one selected output monitor epoch. */
class MonitorSession {
public:
  using Format = MonitorFormat;
  using Status = MonitorStatus;
  /** Select a validated sink and allocate its bounded stream on the control thread. */
  bool start(std::string serial, std::uint64_t epoch, std::uint32_t sample_rate,
             std::uint32_t channels);
  /** Stop the active stream and publish a discontinuity before quiescing callbacks. */
  void stop() noexcept;
  /** Stop and release the selected stream, identity, and format on the control thread. */
  void reset() noexcept;
  /** True when no stream exists or its callback state requires reacquisition. */
  bool needs_restart() const noexcept;
  /** Control-thread restart with a fresh epoch and format. */
  bool restart(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels);
  /** Return the format installed for the active epoch, if any. */
  std::optional<Format> format() const noexcept { return format_; }
  /** Native process seam for the currently selected stream. */
  bool on_process(std::span<const float> samples, std::uint64_t host_time,
                  bool host_time_valid, double source_sample_time,
                  bool sample_time_valid) noexcept;
  /** Pop one bounded PCM block on the control thread; callback memory never escapes. */
  bool pop(coreaudio::CaptureBlock& block) noexcept;
  /** Pop and admit only a block tagged with the currently active session epoch. */
  bool pop_current(coreaudio::CaptureBlock& block) noexcept;
  /** Consume callback error/discontinuity markers for one control-thread poll. */
  Status poll_status() noexcept;
  const std::string& serial() const noexcept { return serial_; }
  std::uint64_t epoch() const noexcept { return epoch_; }
  MonitorStream* native_handoff() noexcept { return stream_.get(); }
  bool accepts_epoch(std::uint64_t epoch) const noexcept {
    return epoch != 0 && epoch == epoch_ && stream_ && !stream_->needs_restart();
  }
  bool active() const noexcept { return stream_ && !stream_->needs_restart(); }
private:
  std::string serial_;
  std::unique_ptr<MonitorStream> stream_;
  std::optional<Format> format_;
  std::uint64_t epoch_{};
  std::uint64_t last_observed_dropped_frames_{0};
  bool last_observed_overflowed_{false};
};
/** Create the provisional PipeWire monitor boundary; ownership stays with the caller. */
std::unique_ptr<MonitorBackend> make_monitor_backend();
}
