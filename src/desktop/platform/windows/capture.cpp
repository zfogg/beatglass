#include "platform/audio_backends.hpp"
#include "platform/windows_loopback.hpp"
#include <algorithm>
#include <cstring>

namespace beatglass::platform {
namespace {
class WasapiCaptureBackend final : public CaptureBackend {
public:
  WasapiCaptureBackend() : loopback_(beatglass::windows::make_wasapi_loopback()) {}

  EndpointSnapshot enumerate(std::chrono::milliseconds timeout) override {
    return discover_endpoints(timeout);
  }

  bool start(const std::string& endpoint_id, std::uint64_t epoch,
             std::uint32_t, std::uint32_t) override {
    if (!loopback_) return false;
    active_ = loopback_->start(endpoint_id, epoch);
    return active_;
  }

  bool pop(CapturedPcmBlock& out) noexcept override {
    if (!loopback_ || !active_) return false;
    beatglass::windows::LoopbackPacket packet{};
    if (!loopback_->pop(packet)) return false;
    out.epoch = packet.epoch;
    out.first_frame = packet.first_frame;
    out.host_time_ns = packet.qpc_100ns * 100ULL;
    out.host_time_valid = packet.timestamp_valid;
    out.sample_rate = packet.sample_rate;
    out.channels = packet.channels;
    out.sample_count = std::min<std::uint32_t>(packet.sample_count, CapturedPcmBlock::max_samples);
    out.discontinuity = packet.discontinuity;
    std::memcpy(out.samples, packet.samples.data(), out.sample_count * sizeof(float));
    return true;
  }

  CaptureStatus poll_status() noexcept override {
    if (!loopback_) return CaptureStatus{false, true, false, false, -1};
    beatglass::windows::LoopbackEvent ev{};
    CaptureStatus st{active_, !active_, false, false, 0};
    while (loopback_->poll(ev)) {
      if (ev.type == beatglass::windows::LoopbackEventType::error ||
          ev.type == beatglass::windows::LoopbackEventType::disconnected) {
        active_ = false;
        st.active = false;
        st.needs_restart = true;
        st.discontinuity = true;
        st.error_code = -1;
      }
    }
    return st;
  }

  void stop() noexcept override {
    active_ = false;
    if (loopback_) loopback_->stop();
  }

private:
  std::unique_ptr<beatglass::windows::Loopback> loopback_;
  bool active_{false};
};
} // namespace

std::unique_ptr<CaptureBackend> make_capture_backend() {
  return std::make_unique<WasapiCaptureBackend>();
}
} // namespace beatglass::platform
