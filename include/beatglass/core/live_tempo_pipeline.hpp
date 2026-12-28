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
namespace detail {
/** Default loudest-channel mono reducer delegating to ``reduce_loudest_channel``. */
struct DefaultChannelReducer {
  bool operator()(std::span<const float> input, std::size_t channels,
                  std::span<float> output) const noexcept {
    return reduce_loudest_channel(input, channels, output);
  }
};
} // namespace detail

/** Platform-neutral PCM packet delivered from a capture backend to ``LiveTempoPipeline``. */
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
 * Handles freshness validation with bounded future clock-skew tolerance, multi-channel
 * loudest-channel reduction, silence expiry, format-change resets, and monotonic revisioned
 * ``PresentationUpdate`` publication. All methods must run on a single owning worker thread. */
template <typename Clock = std::chrono::steady_clock,
          typename Tracker = TempoTracker,
          typename Reducer = detail::DefaultChannelReducer>
class LiveTempoPipeline {
public:
  /** Maximum accepted age of a capture block relative to ``now_ns`` (1 second). */
  static constexpr std::uint64_t kMaxAgeNs = 1000000000ULL;
  /** Maximum tolerated future timestamp skew relative to ``now_ns`` (50 ms) for blocks
   * captured while draining a FIFO after ``now_ns`` was sampled. */
  static constexpr std::uint64_t kMaxFutureSkewNs = 50000000ULL;
  /** Maximum elapsed time without fresh audio before expiring estimates (1 second). */
  static constexpr std::uint64_t kMaxSilenceNs = 1000000000ULL;

  explicit LiveTempoPipeline(std::string configuration_id = "live-tempo-experimental",
                             Reducer reducer = Reducer{})
      : configuration_id_(std::move(configuration_id)), reducer_(std::move(reducer)) {}

  /** Reset DSP state and queue a revisioned clear if any estimate was published. */
  bool clear() noexcept {
    tracker_.reset();
    bpm_.reset();
    observed_.reset();
    rate_ = 0;
    channels_ = 0;
    silent_frames_ = 0;
    have_audio_time_ = false;
    last_audio_ns_ = 0;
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
    have_audio_time_ = false;
    last_audio_ns_ = 0;
    return queue_clear();
  }

  /** Ingest one bounded interleaved float32 capture block at monotonic timestamp ``now_ns``.
   * Returns false on malformed PCM, unrecoverable DSP error, or revision exhaustion. */
  bool ingest(const LiveCaptureChunk& chunk, std::uint64_t now_ns) noexcept {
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
    if (!chunk.host_time_valid) {
      return clear();
    }
    if (chunk.host_time_ns > now_ns) {
      if ((chunk.host_time_ns - now_ns) > kMaxFutureSkewNs) {
        return clear();
      }
    } else if ((now_ns - chunk.host_time_ns) > kMaxAgeNs) {
      return clear();
    }

    if (rate_ != chunk.sample_rate || channels_ != chunk.channels) {
      if (rate_ != 0 || channels_ != 0) {
        if (!clear()) return false;
      }
      rate_ = chunk.sample_rate;
      channels_ = chunk.channels;
      silent_frames_ = 0;
    }

    try {
      mono_.resize(frames);
    } catch (...) {
      publish_clear();
      return false;
    }
    if (!reducer_(chunk.samples, chunk.channels, mono_)) {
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
      have_audio_time_ = false;
      last_audio_ns_ = 0;
      if (tracker_ || bpm_ || observed_ || published_bpm_) {
        tracker_.reset();
        bpm_.reset();
        observed_.reset();
        if (invalidation_generation_ == std::numeric_limits<std::uint64_t>::max()) {
          exhausted_ = true;
          return false;
        }
        ++invalidation_generation_;
        if (published_bpm_) {
          published_bpm_.reset();
          return queue_clear();
        }
      }
      return true;
    }

    last_audio_ns_ = now_ns;
    have_audio_time_ = true;

    try {
      if (!tracker_) {
        tracker_ = std::make_unique<Tracker>(rate_);
      }
      tracker_->process(mono_, chunk.epoch, chunk.first_frame, chunk.discontinuity);
      bpm_ = tracker_->estimate().bpm;
    } catch (...) {
      publish_clear();
      return false;
    }
    observed_ = EventTime{chunk.epoch, chunk.first_frame + frames};

    if (bpm_ && observed_) {
      if (!published_bpm_ || *published_bpm_ != *bpm_) {
        try {
          return queue_tempo(*bpm_, *observed_, now_ns);
        } catch (...) {
          publish_clear();
          return false;
        }
      }
    } else if (published_bpm_) {
      // Tracker reset on discontinuity/re-acquisition while already ingesting the
      // new epoch's first block: clear published presentation without destroying
      // the live tracker or discarding the ingested block.
      if (invalidation_generation_ == std::numeric_limits<std::uint64_t>::max()) {
        exhausted_ = true;
        return false;
      }
      ++invalidation_generation_;
      published_bpm_.reset();
      return queue_clear();
    }
    return true;
  }

  /** Expire stale estimates when more than one second has elapsed since the last fresh block. */
  bool check_staleness(std::uint64_t now_ns) noexcept {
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

  /** Helper reading ``Clock::now()`` as monotonic nanoseconds. */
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
  Reducer reducer_;
  std::unique_ptr<Tracker> tracker_;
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
