#pragma once
#include "beatglass/core/channel_reduction.hpp"
#include "beatglass/core/presentation_gate.hpp"
#include "beatglass/core/results.hpp"
#include "beatglass/core/tempo_tracker.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beatglass {
/** Platform-neutral PCM packet delivered from a capture backend to `LiveTempoPipeline`. */
struct LiveCaptureChunk {
  std::uint64_t epoch{};
  std::uint64_t first_frame{};
  std::uint64_t host_time_ns{};
  std::uint32_t sample_rate{};
  std::uint32_t channels{};
  bool host_time_valid{false};
  bool discontinuity{false};
  std::span<const float> samples;
};

/** Reusable worker-thread live capture-to-aubio tempo pipeline templated on a monotonic clock.
 * Handles freshness validation, multi-channel loudest-channel reduction, silence expiry,
 * format-change resets, and monotonic revisioned `PresentationUpdate` publication.
 * All methods must run on a single owning worker thread. */
template <typename Clock = std::chrono::steady_clock>
class LiveTempoPipeline {
public:
  explicit LiveTempoPipeline(std::string configuration_id = "live-tempo-experimental")
      : configuration_id_(std::move(configuration_id)) {}

  /** Reset DSP state and queue a revisioned clear if any estimate was published. */
  bool clear() noexcept {
    tracker_.reset();
    bpm_.reset();
    observed_.reset();
    rate_ = 0;
    channels_ = 0;
    silent_frames_ = 0;
    if (invalidation_generation_ == std::numeric_limits<std::uint64_t>::max()) {
      exhausted_ = true;
      return false;
    }
    ++invalidation_generation_;
    if (published_bpm_) {
      published_bpm_.reset();
      return queue_clear();
    }
    return true;
  }

  /** Force a revisioned clear (for explicit stop, endpoint switch, or backend loss). */
  bool publish_clear() noexcept {
    tracker_.reset();
    bpm_.reset();
    observed_.reset();
    published_bpm_.reset();
    rate_ = 0;
    channels_ = 0;
    silent_frames_ = 0;
    return queue_clear();
  }

  /** Ingest one bounded interleaved float32 capture block at monotonic timestamp `now_ns`.
   * Returns false on malformed PCM, unrecoverable DSP error, or revision exhaustion. */
  bool ingest(const LiveCaptureChunk& chunk, std::uint64_t now_ns) {
    if (exhausted_) return false;
    if (!chunk.epoch || !chunk.sample_rate || !chunk.channels ||
        chunk.samples.empty() || chunk.samples.size() % chunk.channels != 0) {
      publish_clear();
      return false;
    }
    const std::uint64_t frames = chunk.samples.size() / chunk.channels;
    if (chunk.first_frame > std::numeric_limits<std::uint64_t>::max() - frames) {
      publish_clear();
      return false;
    }
    constexpr std::uint64_t kMaxAgeNs = 1000000000ULL;
    if (!chunk.host_time_valid || chunk.host_time_ns > now_ns ||
        (now_ns - chunk.host_time_ns) > kMaxAgeNs) {
      return clear();
    }

    last_audio_ns_ = now_ns;
    have_audio_time_ = true;
    if (rate_ != chunk.sample_rate || channels_ != chunk.channels) {
      if (!clear()) return false;
      rate_ = chunk.sample_rate;
      channels_ = chunk.channels;
    }

    mono_.resize(frames);
    if (!reduce_loudest_channel(chunk.samples, chunk.channels, mono_)) {
      publish_clear();
      return false;
    }

    bool signal = false;
    for (const float sample : mono_) {
      if (std::abs(sample) > 0.0001f) {
        signal = true;
        break;
      }
    }
    if (signal) {
      silent_frames_ = 0;
    } else {
      silent_frames_ = std::min<std::uint64_t>(rate_, silent_frames_ + frames);
    }
    if (silent_frames_ >= rate_) {
      return clear();
    }

    if (!tracker_) {
      tracker_ = std::make_unique<TempoTracker>(rate_);
    }
    tracker_->process(mono_, chunk.epoch, chunk.first_frame, chunk.discontinuity);
    bpm_ = tracker_->estimate().bpm;
    observed_ = EventTime{chunk.epoch, chunk.first_frame + frames};

    if (bpm_ && observed_) {
      if (!published_bpm_ || *published_bpm_ != *bpm_) {
        return queue_tempo(*bpm_, *observed_, now_ns);
      }
    } else if (published_bpm_) {
      return clear();
    }
    return true;
  }

  /** Expire stale estimates when more than one second has elapsed since the last fresh block. */
  bool check_staleness(std::uint64_t now_ns) noexcept {
    constexpr std::uint64_t kMaxSilenceNs = 1000000000ULL;
    if (have_audio_time_ && now_ns >= last_audio_ns_ &&
        (now_ns - last_audio_ns_) > kMaxSilenceNs) {
      return clear();
    }
    return !exhausted_;
  }

  /** Return and consume the latest coalesced revisioned update, if any. */
  std::optional<PresentationUpdate> take_update() noexcept {
    auto out = std::move(pending_);
    pending_.reset();
    return out;
  }

  /** Return the current BPM estimate, or empty when stopped/silent/acquiring. */
  std::optional<float> bpm() const noexcept { return bpm_; }
  /** Return the exclusive observed frame boundary of the current estimate. */
  std::optional<EventTime> observed_through() const noexcept { return observed_; }
  /** Return the monotonic invalidation generation counter. */
  std::uint64_t invalidation_generation() const noexcept { return invalidation_generation_; }
  /** True if revision or invalidation counters were exhausted. */
  bool exhausted() const noexcept { return exhausted_; }

  /** Helper reading `Clock::now()` as monotonic nanoseconds. */
  static std::uint64_t now_ns() noexcept {
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        Clock::now().time_since_epoch()).count();
    return ns > 0 ? static_cast<std::uint64_t>(ns) : 0;
  }

private:
  bool next_revision() noexcept {
    if (revision_ == std::numeric_limits<std::uint64_t>::max()) {
      exhausted_ = true;
      pending_.reset();
      return false;
    }
    ++revision_;
    return true;
  }

  bool queue_clear() noexcept {
    if (!next_revision()) return false;
    pending_ = PresentationUpdate{revision_, {}};
    return true;
  }

  bool queue_tempo(float bpm, EventTime observed, std::uint64_t publication_ns) {
    if (!next_revision()) return false;
    Snapshot snapshot;
    snapshot.state = TrackingState::tracking;
    snapshot.bpm = bpm;
    snapshot.observed_through = observed;
    snapshot.publication_monotonic_ns = publication_ns;
    snapshot.estimator_version = "aubio-tempo";
    snapshot.configuration_id = configuration_id_;
    pending_ = PresentationUpdate{revision_, std::make_shared<const Snapshot>(std::move(snapshot))};
    published_bpm_ = bpm;
    return true;
  }

  std::string configuration_id_;
  std::unique_ptr<TempoTracker> tracker_;
  std::vector<float> mono_;
  std::optional<float> bpm_;
  std::optional<float> published_bpm_;
  std::optional<EventTime> observed_;
  std::optional<PresentationUpdate> pending_;
  std::uint32_t rate_{};
  std::uint32_t channels_{};
  std::uint64_t silent_frames_{};
  std::uint64_t revision_{};
  std::uint64_t invalidation_generation_{};
  std::uint64_t last_audio_ns_{};
  bool have_audio_time_{false};
  bool exhausted_{false};
};
} // namespace beatglass
