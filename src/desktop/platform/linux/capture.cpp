#include "platform/audio_backends.hpp"
#include <cerrno>
#if defined(BEATGLASS_HAS_PIPEWIRE)
#include "beatglass/capture/pipewire_source.hpp"
#include <algorithm>
#include <cstring>
#endif

namespace beatglass::platform {
#if defined(BEATGLASS_HAS_PIPEWIRE)
namespace {
class PipeWireCaptureBackend final : public CaptureBackend {
public:
  PipeWireCaptureBackend() : backend_(beatglass::pipewire::make_monitor_backend()) {}

  EndpointSnapshot enumerate(std::chrono::milliseconds timeout) override {
    return discover_endpoints(timeout);
  }

  bool start(const std::string& endpoint_id, std::uint64_t epoch,
             std::uint32_t sample_rate, std::uint32_t channels) override {
    return backend_ && backend_->start_stream(endpoint_id, epoch, sample_rate, channels);
  }

  bool pop(CapturedPcmBlock& out) noexcept override {
    if (!backend_) return false;
    beatglass::coreaudio::CaptureBlock raw{};
    if (!backend_->pop_current(raw)) return false;
    out.epoch = raw.epoch;
    out.first_frame = raw.first_frame;
    out.host_time_ns = raw.host_time;
    out.sample_rate = raw.sample_rate;
    out.channels = raw.channels;
    out.sample_count = std::min<std::uint32_t>(raw.sample_count, CapturedPcmBlock::max_samples);
    out.host_time_valid = raw.host_time_valid;
    out.discontinuity = raw.discontinuity;
    std::memcpy(out.samples, raw.samples.data(), out.sample_count * sizeof(float));
    return true;
  }

  CaptureStatus poll_status() noexcept override {
    if (!backend_) return CaptureStatus{false, true, false, false, -ENODEV};
    const auto st = backend_->poll_status();
    return CaptureStatus{st.active, st.needs_restart, st.discontinuity, st.overflowed, st.error_code};
  }

  void stop() noexcept override {
    if (backend_) {
      backend_->stop();
      backend_->reset();
    }
  }

private:
  std::unique_ptr<beatglass::pipewire::MonitorBackend> backend_;
};
} // namespace

std::unique_ptr<CaptureBackend> make_capture_backend() {
  return std::make_unique<PipeWireCaptureBackend>();
}
#else
std::unique_ptr<CaptureBackend> make_capture_backend() { return nullptr; }
#endif
} // namespace beatglass::platform
