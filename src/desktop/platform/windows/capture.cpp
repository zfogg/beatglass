#include "platform/audio_backends.hpp"
#include "platform/windows_loopback.hpp"
#include <algorithm>
#include <cstring>
#include <limits>

namespace beatglass::platform {
namespace {
class WasapiCaptureBackend final : public CaptureBackend {
public:
  WasapiCaptureBackend() : loopback_(std::make_unique<beatglass::windows::Loopback>()) {}

  EndpointSnapshot enumerate(std::chrono::milliseconds timeout) override {
    return discover_endpoints(timeout);
  }

  bool start(const std::string& endpoint_id, std::uint64_t epoch,
             std::uint32_t, std::uint32_t) override {
    if (!loopback_) return false;
    stop();
    active_ = loopback_->start(endpoint_id, epoch);
    last_dropped_frames_ = active_ ? loopback_->dropped_frames() : 0;
    return active_;
  }

  bool pop(CapturedPcmBlock& out) noexcept override {
    if (!loopback_ || !active_) return false;
    beatglass::windows::LoopbackPacket packet{};
    if (!loopback_->pop(packet)) return false;
    out.epoch = packet.epoch;
    out.first_frame = packet.first_frame;
    constexpr auto kMaxSafeQpc = (std::numeric_limits<std::uint64_t>::max)() / 100ULL;
    if (packet.timestamp_valid && packet.qpc_100ns <= kMaxSafeQpc) {
      out.host_time_ns = packet.qpc_100ns * 100ULL;
      out.host_time_valid = true;
    } else {
      out.host_time_ns = 0;
      out.host_time_valid = false;
    }
    out.sample_rate = packet.sample_rate;
    out.channels = packet.channels;
    out.sample_count = std::min<std::uint32_t>(packet.sample_count, CapturedPcmBlock::max_samples);
    out.discontinuity = packet.discontinuity;
    std::memcpy(out.samples, packet.samples.data(), out.sample_count * sizeof(float));
    return true;
  }

  CaptureStatus poll_status() noexcept override {
    if (!loopback_) return CaptureStatus{false, true, false, false, -1};
    beatglass::windows::Loopback::Event ev{};
    CaptureStatus st{active_, !active_, false, false, 0};
    while (loopback_->pop_event(ev)) {
      if (ev.state == beatglass::windows::Loopback::State::interrupted) {
        active_ = false;
        st.active = false;
        st.needs_restart = true;
        st.discontinuity = true;
        st.error_code = ev.error_code != 0 ? static_cast<int>(ev.error_code) : -1;
      }
    }
    if (active_ && loopback_->state() == beatglass::windows::Loopback::State::interrupted) {
      active_ = false;
      st.active = false;
      st.needs_restart = true;
      st.discontinuity = true;
      if (st.error_code == 0) {
        const auto code = loopback_->error_code();
        st.error_code = code != 0 ? static_cast<int>(code) : -1;
      }
    }
    const auto dropped = loopback_->dropped_frames();
    if (dropped > last_dropped_frames_) {
      last_dropped_frames_ = dropped;
      st.overflowed = true;
      st.discontinuity = true;
    }
    return st;
  }

  void stop() noexcept override {
    active_ = false;
    last_dropped_frames_ = 0;
    if (loopback_) loopback_->stop();
  }

private:
  std::unique_ptr<beatglass::windows::Loopback> loopback_;
  std::uint64_t last_dropped_frames_{0};
  bool active_{false};
};
} // namespace

std::unique_ptr<CaptureBackend> make_capture_backend() {
  return std::make_unique<WasapiCaptureBackend>();
}
} // namespace beatglass::platform
