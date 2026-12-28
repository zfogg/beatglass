#pragma once
#include "beatglass/capture/pipewire_source.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>

namespace beatglass::pipewire::detail {
/** Validate an interleaved F32 PipeWire chunk's byte bounds and stride against the channel count.
 * Accepts frame stride (``channels * sizeof(float)``) and rejects misaligned, empty,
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
  if (stride != static_cast<std::int32_t>(frame_bytes)) return false;
  if (offset % sizeof(float) != 0 || offset > maxsize || sample_bytes > maxsize - offset) {
    return false;
  }
  return true;
}

/** Convert PipeWire graph clock ticks (``ticks * rate_num / rate_denom`` seconds) into
 * stream sample frames at ``stream_rate``. Accepts ``ticks == 0`` and returns false
 * when ``rate_num``, ``rate_denom``, or ``stream_rate`` is zero. */
inline bool pw_ticks_to_stream_samples(std::uint64_t ticks,
                                       std::uint32_t rate_num,
                                       std::uint32_t rate_denom,
                                       std::uint32_t stream_rate,
                                       double& out_samples) noexcept {
  if (rate_num == 0 || rate_denom == 0 || stream_rate == 0) {
    out_samples = 0.0;
    return false;
  }
  const double seconds =
      static_cast<double>(ticks) *
      (static_cast<double>(rate_num) / static_cast<double>(rate_denom));
  out_samples = seconds * static_cast<double>(stream_rate);
  return std::isfinite(out_samples);
}

/** RT-safe, allocation-free PipeWire graph clock continuity tracker.
 * Detects backward tick jumps, missed quanta, and loss of previously valid graph timing. */
class PwClockContinuity {
public:
  /** Reset tracking state at stream connect or teardown. */
  void reset() noexcept {
    have_prev_ = false;
    prev_ticks_ = 0;
    expected_sample_time_ = 0.0;
    prev_frames_ = 0;
  }

  /** Observe one callback's graph ticks, converted stream sample time, and frame count.
   * Returns true when a discontinuity is detected relative to the previous callback. */
  bool observe(std::uint64_t ticks, double source_sample_time,
               bool sample_time_valid, std::uint64_t frames) noexcept {
    if (!sample_time_valid || !std::isfinite(source_sample_time)) {
      const bool lost_clock = have_prev_;
      have_prev_ = false;
      return lost_clock;
    }
    bool discontinuity = false;
    if (have_prev_) {
      const double tolerance = std::max<double>(64.0, static_cast<double>(prev_frames_) * 0.5);
      if (ticks < prev_ticks_ ||
          std::abs(source_sample_time - expected_sample_time_) > tolerance) {
        discontinuity = true;
      }
    }
    have_prev_ = true;
    prev_ticks_ = ticks;
    prev_frames_ = frames;
    expected_sample_time_ = source_sample_time + static_cast<double>(frames);
    return discontinuity;
  }

private:
  bool have_prev_{false};
  std::uint64_t prev_ticks_{0};
  std::uint64_t prev_frames_{0};
  double expected_sample_time_{0.0};
};

/** Push an interleaved F32 buffer into ``handoff``, splitting oversized spans into
 * frame-aligned slices of at most ``CaptureBlock::max_samples`` floats. RT-safe and
 * allocation-free; returns false if the format is invalid or ``handoff`` rejects a slice. */
inline bool push_frame_aligned_chunks(std::span<const float> samples,
                                      std::uint32_t sample_rate,
                                      std::uint32_t channels,
                                      std::uint64_t host_time,
                                      bool host_time_valid,
                                      double source_sample_time,
                                      bool sample_time_valid,
                                      bool discontinuity,
                                      MonitorStream& handoff) noexcept {
  if (sample_rate == 0 || channels == 0 || samples.empty() ||
      samples.size() % channels != 0) {
    return false;
  }
  const std::size_t max_frames_per_slice =
      coreaudio::CaptureBlock::max_samples / channels;
  if (max_frames_per_slice == 0) return false;
  const std::size_t total_frames = samples.size() / channels;
  std::size_t frame_offset = 0;
  while (frame_offset < total_frames) {
    const std::size_t slice_frames =
        std::min(total_frames - frame_offset, max_frames_per_slice);
    const auto slice = samples.subspan(frame_offset * channels, slice_frames * channels);
    std::uint64_t slice_host_time = 0;
    if (host_time_valid) {
      const std::uint64_t whole_secs = frame_offset / sample_rate;
      const std::uint64_t rem_frames = frame_offset % sample_rate;
      const std::uint64_t offset_ns =
          whole_secs * 1000000000ULL +
          (rem_frames * 1000000000ULL) / sample_rate;
      slice_host_time = host_time + offset_ns;
    }
    const double slice_sample_time =
        sample_time_valid ? (source_sample_time + static_cast<double>(frame_offset)) : 0.0;
    const bool slice_discontinuity = (frame_offset == 0) ? discontinuity : false;
    if (!handoff.push(slice, slice_host_time, host_time_valid, slice_discontinuity,
                      slice_sample_time, sample_time_valid)) {
      return false;
    }
    frame_offset += slice_frames;
  }
  return true;
}

/** Linux-only control-thread seam for native ``pw_stream`` ownership. */
class StreamOwner {
public:
  struct Config {
    std::string serial;
    std::uint32_t sample_rate{};
    std::uint32_t channels{};
  };
  virtual ~StreamOwner() = default;
  /** Control-thread connect contract; callback ownership remains with ``handoff``. */
  virtual bool connect(const Config& config, MonitorStream& handoff) = 0;
  /** True while the native stream is connected and callback admission is valid. */
  virtual bool connected() const noexcept = 0;
  /** Native callback boundary; implementations copy bounded PCM into ``handoff``. */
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
/** Create the native Linux PipeWire stream owner when ``BEATGLASS_HAS_PIPEWIRE`` is compiled in. */
std::unique_ptr<StreamOwner> make_linux_stream_owner();
} // namespace beatglass::pipewire::detail
