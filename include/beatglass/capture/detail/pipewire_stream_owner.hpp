#pragma once
#include "beatglass/capture/pipewire_source.hpp"
#include <cstdint>
#include <memory>
#include <span>

namespace beatglass::pipewire::detail {
/** Validate an interleaved F32 PipeWire chunk's byte bounds and stride against the channel count.
 * Accepts frame stride (`channels * sizeof(float)`) for multi-channel interleaved F32 buffers
 * as well as sample stride (`sizeof(float)`) for mono streams, and rejects misaligned, empty,
 * oversized, or partial-frame chunks. */
inline bool valid_interleaved_f32_chunk(std::uint32_t sample_bytes,
                                        std::uint32_t offset,
                                        std::uint32_t maxsize,
                                        std::int32_t stride,
                                        std::uint32_t channels) noexcept {
  if (channels == 0 || sample_bytes == 0) return false;
  const std::size_t frame_bytes = static_cast<std::size_t>(channels) * sizeof(float);
  if (frame_bytes == 0 || frame_bytes > static_cast<std::size_t>(INT32_MAX)) return false;
  if (sample_bytes % frame_bytes != 0) return false;
  const bool stride_ok =
      stride == static_cast<std::int32_t>(frame_bytes) ||
      (channels == 1 && stride == static_cast<std::int32_t>(sizeof(float)));
  if (!stride_ok) return false;
  if (offset % sizeof(float) != 0 || offset > maxsize || sample_bytes > maxsize - offset) {
    return false;
  }
  return true;
}

/** Convert PipeWire graph clock ticks (`ticks * rate_num / rate_denom` seconds) into
 * stream sample frames at `stream_rate`. Returns false when inputs are non-positive. */
inline bool pw_ticks_to_stream_samples(std::int64_t ticks,
                                       std::uint32_t rate_num,
                                       std::uint32_t rate_denom,
                                       std::uint32_t stream_rate,
                                       double& out_samples) noexcept {
  if (ticks <= 0 || rate_num == 0 || rate_denom == 0 || stream_rate == 0) {
    out_samples = 0.0;
    return false;
  }
  const double seconds =
      static_cast<double>(ticks) *
      (static_cast<double>(rate_num) / static_cast<double>(rate_denom));
  out_samples = seconds * static_cast<double>(stream_rate);
  return true;
}

/** Linux-only control-thread seam for native pw_stream ownership. */
class StreamOwner {
public:
  struct Config {
    std::string serial;
    std::uint32_t sample_rate{};
    std::uint32_t channels{};
  };
  virtual ~StreamOwner() = default;
  /** Control-thread connect contract; callback ownership remains with handoff. */
  virtual bool connect(const Config& config, MonitorStream& handoff) = 0;
  /** True while the native stream is connected and callback admission is valid. */
  virtual bool connected() const noexcept = 0;
  /** Native callback boundary; implementations copy bounded PCM into handoff. */
  virtual bool process(std::span<const float> samples, std::uint64_t host_time,
                       bool host_time_valid, double source_sample_time,
                       bool sample_time_valid, bool discontinuity,
                       MonitorStream& handoff) noexcept = 0;
  /** Native state/error callback boundary; closes callback admission. */
  virtual void report_error(int error_code, MonitorStream& handoff) noexcept = 0;
  virtual void stop() noexcept = 0;
};
/** Create the active platform stream owner (Linux PipeWire when enabled, unavailable stub otherwise). */
std::unique_ptr<StreamOwner> make_stream_owner();
/** Create the native Linux PipeWire stream owner when `BEATGLASS_HAS_PIPEWIRE` is compiled in. */
std::unique_ptr<StreamOwner> make_linux_stream_owner();
} // namespace beatglass::pipewire::detail
