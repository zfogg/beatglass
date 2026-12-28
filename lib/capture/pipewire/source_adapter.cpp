#include "beatglass/capture/pipewire_source.hpp"
#include "beatglass/capture/detail/pipewire_stream_owner.hpp"
#include "beatglass/core/telemetry.hpp"
#include <cctype>
#include <chrono>
#include <limits>

namespace beatglass::pipewire {
namespace {
bool valid_serial(const std::string& serial) noexcept {
  if (serial.empty()) return false;
  bool non_space = false;
  for (const unsigned char byte : serial) {
    if (byte == 0) return false;
    if (!std::isspace(byte)) non_space = true;
  }
  return non_space;
}
}
MonitorStream::MonitorStream(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels) noexcept
    : fifo_(std::make_unique<coreaudio::CaptureFifo>(epoch, sample_rate, channels)) {
  discontinuity_pending_.store(true, std::memory_order_release);
  status_discontinuity_.store(false, std::memory_order_release);
}
bool MonitorStream::push(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
                         bool discontinuity, double source_sample_time, bool sample_time_valid) noexcept {
  const bool accepted = !stopped_ && fifo_->push(samples, host_time, host_time_valid,
      discontinuity || discontinuity_pending_.exchange(false, std::memory_order_acq_rel),
      source_sample_time, sample_time_valid);
  if (!accepted) discontinuity_pending_.store(true, std::memory_order_release);
  if (!accepted) status_discontinuity_.store(true, std::memory_order_release);
  return accepted;
}
bool MonitorStream::on_process(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
                               double source_sample_time, bool sample_time_valid) noexcept {
  return push(samples, host_time, host_time_valid, false, source_sample_time, sample_time_valid);
}
void MonitorStream::on_error(int error_code) noexcept {
  error_code_.store(error_code, std::memory_order_release);
  discontinuity_pending_.store(true, std::memory_order_release);
  status_discontinuity_.store(true, std::memory_order_release);
  stopped_ = true;
}
int MonitorStream::error_code() const noexcept { return error_code_.load(std::memory_order_acquire); }
int MonitorStream::take_error() noexcept { return error_code_.exchange(0, std::memory_order_acq_rel); }
bool MonitorStream::take_discontinuity() noexcept {
  return status_discontinuity_.exchange(false, std::memory_order_acq_rel);
}
bool MonitorStream::needs_restart() const noexcept {
  return stopped_.load(std::memory_order_acquire) || error_code() != 0;
}
bool MonitorStream::restart(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels) {
  if (!needs_restart()) return false;
  if (!epoch || !sample_rate || !channels) return false;
  auto next = std::make_unique<coreaudio::CaptureFifo>(epoch, sample_rate, channels);
  fifo_ = std::move(next);
  error_code_.store(0, std::memory_order_release);
  discontinuity_pending_.store(true, std::memory_order_release);
  status_discontinuity_.store(false, std::memory_order_release);
  stopped_.store(false, std::memory_order_release);
  return true;
}
bool MonitorStream::pop(coreaudio::CaptureBlock& block) noexcept { return fifo_ && fifo_->pop(block); }
void MonitorStream::stop() noexcept {
  discontinuity_pending_.store(true, std::memory_order_release);
  status_discontinuity_.store(true, std::memory_order_release);
  stopped_.store(true, std::memory_order_release);
}
bool MonitorStream::overflowed() const noexcept { return fifo_ && fifo_->exhausted(); }
std::uint64_t MonitorStream::dropped_frames() const noexcept { return fifo_ ? fifo_->dropped_frames() : 0; }
bool MonitorSession::start(std::string serial, std::uint64_t epoch, std::uint32_t sample_rate,
                           std::uint32_t channels) {
  telemetry::SpanScope span(telemetry::OperationId::capture_connect);
  span.set_attribute("beatglass.capture.backend", "pipewire");
  span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(sample_rate));
  span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(channels));
  if (stream_ && !stream_->needs_restart()) {
    span.set_error("capture.already_active", "PipeWire monitor session already active");
    return false;
  }
  if (!valid_serial(serial) || !epoch || !sample_rate || !channels) {
    span.set_error("capture.invalid_config", "Invalid PipeWire monitor session parameters");
    return false;
  }
  auto next = std::make_unique<MonitorStream>(epoch, sample_rate, channels);
  serial_ = std::move(serial);
  stream_ = std::move(next);
  format_ = Format{sample_rate, channels};
  epoch_ = epoch;
  last_observed_dropped_frames_ = 0;
  last_observed_overflowed_ = false;
  span.set_attribute("beatglass.capture.epoch", static_cast<std::int64_t>(epoch));
  return true;
}
void MonitorSession::stop() noexcept { if (stream_) stream_->stop(); }
void MonitorSession::reset() noexcept {
  if (stream_) stream_->stop();
  stream_.reset();
  serial_.clear();
  format_.reset();
  epoch_ = 0;
  last_observed_dropped_frames_ = 0;
  last_observed_overflowed_ = false;
}
bool MonitorSession::needs_restart() const noexcept { return !stream_ || stream_->needs_restart(); }
bool MonitorSession::restart(std::uint64_t epoch, std::uint32_t sample_rate, std::uint32_t channels) {
  if (!stream_ || !stream_->needs_restart()) return false;
  if (!epoch || epoch == epoch_) return false;
  const bool restarted = stream_ && stream_->restart(epoch, sample_rate, channels);
  if (restarted) {
    format_ = Format{sample_rate, channels};
    epoch_ = epoch;
    last_observed_dropped_frames_ = 0;
    last_observed_overflowed_ = false;
  }
  return restarted;
}
bool MonitorSession::on_process(std::span<const float> samples, std::uint64_t host_time,
                                bool host_time_valid, double source_sample_time,
                                bool sample_time_valid) noexcept {
  return stream_ && stream_->on_process(samples, host_time, host_time_valid,
                                        source_sample_time, sample_time_valid);
}
bool MonitorSession::pop(coreaudio::CaptureBlock& block) noexcept {
  return stream_ && stream_->pop(block);
}
bool MonitorSession::pop_current(coreaudio::CaptureBlock& block) noexcept {
  while (pop(block)) {
    if (accepts_epoch(block.epoch)) return true;
  }
  return false;
}
MonitorSession::Status MonitorSession::poll_status() noexcept {
  Status status;
  status.serial = serial_;
  status.format = format_;
  status.epoch = epoch_;
  status.active = static_cast<bool>(stream_) && !stream_->needs_restart();
  if (!stream_) return status;
  status.needs_restart = stream_->needs_restart();
  status.error_code = stream_->take_error();
  status.discontinuity = stream_->take_discontinuity();
  status.overflowed = stream_->overflowed();

  const std::uint64_t current_dropped = stream_->dropped_frames();
  const std::uint64_t dropped_delta =
      current_dropped >= last_observed_dropped_frames_
          ? current_dropped - last_observed_dropped_frames_
          : current_dropped;
  last_observed_dropped_frames_ = current_dropped;

  const bool overflow_edge = status.overflowed && !last_observed_overflowed_;
  last_observed_overflowed_ = status.overflowed;

  if (dropped_delta > 0) {
    telemetry::record_metric(telemetry::MetricId::capture_dropped_frames,
                             static_cast<double>(dropped_delta));
  }
  if (status.discontinuity || dropped_delta > 0 || overflow_edge || status.error_code != 0) {
    telemetry::record_metric(telemetry::MetricId::capture_discontinuities, 1.0);
    telemetry::SpanScope span(telemetry::OperationId::capture_discontinuity);
    span.set_attribute("beatglass.capture.backend", "pipewire");
    span.set_attribute("beatglass.capture.overflowed", status.overflowed);
    span.set_attribute("beatglass.capture.discontinuity", status.discontinuity);
    const auto clamped_dropped =
        dropped_delta > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
            ? std::numeric_limits<std::int64_t>::max()
            : static_cast<std::int64_t>(dropped_delta);
    span.set_attribute("beatglass.capture.dropped_frames", clamped_dropped);
    span.set_attribute("beatglass.capture.error_code", static_cast<std::int64_t>(status.error_code));
    if (status.error_code != 0) {
      span.set_error("capture.pipewire.stream_error", "PipeWire stream reported error");
    }
  }
  return status;
}
namespace {
class DiscoveryBoundary final : public MonitorBackend {
public:
  DiscoveryBoundary() : owner_(detail::make_stream_owner()) {}
  Discovery enumerate(std::chrono::milliseconds timeout) override {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    auto result = discover_sinks(timeout);
    if (!result.retryable()) return result;
    const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
        deadline - std::chrono::steady_clock::now());
    if (remaining <= std::chrono::milliseconds::zero()) return result;
    return discover_sinks(remaining);
  }
  bool start(const std::string&, std::uint64_t) override { return false; }
  bool start_stream(const std::string& serial, std::uint64_t epoch,
                    std::uint32_t sample_rate, std::uint32_t channels) override {
    if (!session_.needs_restart() || !valid_serial(serial) || !epoch ||
        !sample_rate || !channels) {
      return false;
    }
    if (owner_) owner_->stop();
    if (!session_.start(serial, epoch, sample_rate, channels)) return false;
    if (!owner_ || !session_.native_handoff() ||
        !owner_->connect({serial, sample_rate, channels}, *session_.native_handoff())) {
      if (owner_) owner_->stop();
      session_.reset();
      return false;
    }
    return true;
  }
  bool reacquire(const std::string& serial, std::uint64_t epoch,
                 std::uint32_t sample_rate, std::uint32_t channels) override {
    if (!valid_serial(serial) || !epoch || !sample_rate || !channels) return false;
    if (epoch == session_.epoch()) return false;
    if (owner_) owner_->stop();
    session_.reset();
    if (!session_.start(serial, epoch, sample_rate, channels)) return false;
    if (!owner_ || !session_.native_handoff() ||
        !owner_->connect({serial, sample_rate, channels}, *session_.native_handoff())) {
      if (owner_) owner_->stop();
      session_.reset();
      return false;
    }
    return true;
  }
  bool restart_stream(std::uint64_t epoch, std::uint32_t sample_rate,
                      std::uint32_t channels) override {
    if (!session_.needs_restart() || !epoch || epoch == session_.epoch() ||
        !sample_rate || !channels) {
      return false;
    }
    if (owner_) owner_->stop();
    if (!session_.restart(epoch, sample_rate, channels)) return false;
    if (!owner_ || !session_.native_handoff() ||
        !owner_->connect({session_.serial(), sample_rate, channels},
                         *session_.native_handoff())) {
      if (owner_) owner_->stop();
      session_.reset();
      return false;
    }
    return true;
  }
  std::string selected_serial() const override { return session_.serial(); }
  std::optional<MonitorFormat> selected_format() const noexcept override {
    return owner_ && owner_->connected() ? session_.format() : std::nullopt;
  }
  std::uint64_t selected_epoch() const noexcept override { return session_.epoch(); }
  bool selected_active() const noexcept override {
    return session_.active() && owner_ && owner_->connected();
  }
  bool accepts_epoch(std::uint64_t epoch) const noexcept override {
    return session_.accepts_epoch(epoch) && owner_ && owner_->connected();
  }
  bool pop(coreaudio::CaptureBlock& block) noexcept override { return session_.pop(block); }
  bool pop_current(coreaudio::CaptureBlock& block) noexcept override {
    return owner_ && owner_->connected() && session_.pop_current(block);
  }
  MonitorStatus poll_status() noexcept override {
    auto status = session_.poll_status();
    if (!owner_ || !owner_->connected()) {
      status.active = false;
      status.needs_restart = true;
    }
    return status;
  }
  bool stop() noexcept override {
    if (owner_) owner_->stop();
    session_.stop();
    return true;
  }
  void reset() noexcept override {
    if (owner_) owner_->stop();
    session_.reset();
  }
private:
  MonitorSession session_;
  std::unique_ptr<detail::StreamOwner> owner_;
};
}
std::unique_ptr<MonitorBackend> make_monitor_backend() { return std::make_unique<DiscoveryBoundary>(); }
}
