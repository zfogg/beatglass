#pragma once

#include "beatglass/core/channel_reduction.hpp"
#include "beatglass/core/harmony.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include "beatglass/core/presentation_gate.hpp"
#include "beatglass/core/results.hpp"
#include "beatglass/core/tonal_engine.hpp"
#include "beatglass/core/visualization.hpp"
#include "beatglass/core/waveform_cache.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beatglass {

/** Complete offline track analysis result produced by the shared musical intelligence pipeline.
 * All frame indices belong to the track's decoded PCM timeline at sample_rate.
 * No source file handles are retained; safe to serialize to SQLite cache or pass to UI.
 */
struct TrackAnalysisResult {
  /** Schema version for cache serialization compatibility. */
  static constexpr int kSchemaVersion = 2;
  /** Engine identifier persisted in cache identity and result provenance. */
  std::string engine_version{"beatglass-musical-intelligence-v2"};
  /** Configuration identifier persisted in cache identity and result provenance. */
  std::string configuration_id{"shared-kfr-hpcp-viterbi-v2"};
  /** Source audio format label (for example "WAV", "FLAC", "MP3"). */
  std::string format;
  /** Decoded sample rate in Hz. */
  std::uint32_t sample_rate{};
  /** Decoded channel count. */
  std::uint32_t channels{};
  /** Total decoded frames. */
  std::uint64_t total_frames{};
  /** Track duration in seconds. */
  double duration_seconds{};
  /** Disambiguated track BPM, or absent when no steady pulse is detected. */
  std::optional<float> bpm;
  /** Tempo uncertainty classification. */
  UncertaintyLevel tempo_uncertainty{UncertaintyLevel::unknown};
  /** Validated track-level key with Camelot code, alternative key, and uncertainty. */
  KeyEstimate track_key;
  /** Detected beat frame positions across the track. */
  std::vector<std::uint64_t> beat_frames;
  /** Timestamped, Viterbi-smoothed non-overlapping chord segments. */
  std::vector<ChordSegment> chords;
  /** Compact min/max waveform envelope buckets for instant track-detail rendering. */
  std::vector<WaveformBucket> waveform;
  /** Compact preview FFT spectrum magnitudes (up to VisualizationFrame::spectrum_size). */
  std::vector<float> spectrum;
  /** Estimated A4 tuning offset in semitones. */
  float tuning_offset_semitones{};
};

/** Tempo and beat-phase state produced by MusicalIntelligenceEngine. */
struct TempoPhaseEstimate {
  /** Disambiguated BPM, or absent when unknown. */
  std::optional<float> bpm;
  /** Alternative octave/tempo candidates (half/double/competing). */
  std::vector<Candidate> candidates;
  /** Continuous beat phase in [0.0, 1.0) at observed_through. */
  float beat_phase{};
  /** Honest uncertainty level for tempo. */
  UncertaintyLevel uncertainty{UncertaintyLevel::unknown};
  /** Total beats emitted in the current acquisition. */
  std::uint64_t beat_count{};
  /** Recent beat frames (bounded in live mode, full track in offline mode). */
  std::vector<Beat> beats;
};

/** Combined worker-owned musical intelligence engine shared by offline file analysis and live DJ monitoring.
 *
 * Computes:
 *  - Onset-flux + autocorrelation tempo with half/double-tempo octave disambiguation
 *  - Continuous phase-locked beat grid and beat phase in [0, 1)
 *  - Tuning-compensated HPCP chroma, rolling key, track key, Camelot codes, and alternatives
 *  - Causal live chord tracking with hysteresis, and offline Viterbi chord segmentation
 *  - Honest uncertainty tiers for silence, noise, percussion-only audio, and clashing mixes
 *
 * Single-threaded, worker-owned, bounded memory in live mode. Never call on an audio capture callback.
 */
class MusicalIntelligenceEngine {
public:
  /** Construct an engine for the given sample rate.
   * @param sample_rate Frames per second in [8000, 192000] (tonal key/chord analysis requires >= 12000 Hz;
   *        rates in [8000, 12000) preserve onset-based tempo/beat tracking with honest unknown tonal state).
   * @param offline_mode Retain full-track beat frames and tonal frames for Viterbi chord segmentation.
   * @throws std::invalid_argument if sample_rate is unsupported.
   */
  explicit MusicalIntelligenceEngine(std::uint32_t sample_rate, bool offline_mode = false);
  /** Destroy FFT plans and state on the owning worker. */
  ~MusicalIntelligenceEngine();
  MusicalIntelligenceEngine(const MusicalIntelligenceEngine&) = delete;
  MusicalIntelligenceEngine& operator=(const MusicalIntelligenceEngine&) = delete;

  /** Consume finite contiguous mono PCM for the current epoch.
   * Epoch changes, frame gaps, or discontinuity=true reset rolling state cleanly.
   */
  void process(std::span<const float> mono_samples, std::uint64_t epoch,
               std::uint64_t first_frame, bool discontinuity = false);

  /** Reset all rhythmic and tonal state cleanly (for example on manual DJ reacquire or silence). */
  void reset() noexcept;

  /** Set a manual DJ BPM octave multiplier (0.5f, 1.0f, or 2.0f); clamped to supported values. */
  void set_tempo_multiplier(float multiplier) noexcept;

  /** Return the current manual BPM multiplier (0.5f, 1.0f, or 2.0f). */
  float tempo_multiplier() const noexcept;

  /** Return the latest tempo and beat-phase estimate. */
  TempoPhaseEstimate tempo_estimate() const;

  /** Return the latest tonal snapshot (rolling key, track key, chord, recent chords). */
  TonalSnapshot tonal_snapshot() const;

  /** Build a unified Snapshot for live presentation or offline inspection. */
  Snapshot snapshot(std::int64_t publication_monotonic_ns,
                    const std::string& configuration_id = "shared-musical-intelligence") const;

  /** Finalize an offline TrackAnalysisResult from all audio processed since construction/reset. */
  TrackAnalysisResult finalize_track(const std::string& format, std::uint32_t channels,
                                     std::uint64_t total_frames,
                                     std::vector<WaveformBucket> waveform = {},
                                     std::vector<float> spectrum = {}) const;

  /** Return the normalized recent RMS signal level in [0.0, 1.0]. */
  float signal_level() const noexcept;

  /** Return the current tracking lifecycle state. */
  TrackingState tracking_state() const noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

/** Shared worker-thread live capture-to-musical-intelligence pipeline for DJ monitoring and overlay.
 *
 * Replaces tempo-only live pipelines: ingests interleaved float32 capture chunks, validates
 * freshness/continuity, reduces multi-channel audio, runs MusicalIntelligenceEngine + bounded
 * VisualizationProcessor, and emits coalesced revisioned PresentationUpdates and VisualizationFrames.
 */
class LiveMusicalPipeline {
public:
  /** Maximum accepted age of a capture block relative to now_ns (1 second). */
  static constexpr std::uint64_t kMaxAgeNs = 1000000000ULL;
  /** Maximum tolerated future timestamp skew relative to now_ns (50 ms). */
  static constexpr std::uint64_t kMaxFutureSkewNs = 50000000ULL;
  /** Maximum elapsed time without fresh audio before expiring estimates (1.5 seconds). */
  static constexpr std::uint64_t kMaxSilenceNs = 1500000000ULL;
  /** Minimum interval between periodic live snapshot publications (~30 ms for smooth beat phase). */
  static constexpr std::uint64_t kPublishIntervalNs = 30000000ULL;

  explicit LiveMusicalPipeline(std::string configuration_id = "desktop-live-musical-intelligence");
  ~LiveMusicalPipeline();
  LiveMusicalPipeline(const LiveMusicalPipeline&) = delete;
  LiveMusicalPipeline& operator=(const LiveMusicalPipeline&) = delete;

  /** Reset DSP state and queue a revisioned clear if any estimate was published. */
  bool clear() noexcept;

  /** Force a revisioned clear (for explicit stop, endpoint switch, reset/reacquire, or backend loss). */
  bool publish_clear() noexcept;

  /** Set manual DJ tempo octave multiplier (0.5x, 1.0x, or 2.0x) and republish on next tick. */
  void set_tempo_multiplier(float multiplier) noexcept;

  /** Return current manual DJ tempo multiplier. */
  float tempo_multiplier() const noexcept;

  /** Ingest one bounded interleaved float32 capture block at monotonic timestamp now_ns. */
  bool ingest(const LiveCaptureChunk& chunk, std::uint64_t now_ns) noexcept;

  /** Expire stale estimates when more than kMaxSilenceNs has elapsed since the last fresh block. */
  bool check_staleness(std::uint64_t now_ns) noexcept;

  /** Return and consume the latest coalesced revisioned PresentationUpdate, if any. */
  std::optional<PresentationUpdate> take_update() noexcept;

  /** Return and consume the latest bounded live VisualizationFrame (waveform + FFT), if any. */
  std::optional<VisualizationFrame> take_visualization() noexcept;

  /** Return true if a visualization clear was triggered (discontinuity/stop/silence). */
  bool consume_visualization_cleared() noexcept;

  /** Return the current BPM estimate, or empty when stopped/silent/acquiring. */
  std::optional<float> bpm() const noexcept;

  /** Return the exclusive observed frame boundary of the current estimate. */
  std::optional<EventTime> observed_through() const noexcept;

  /** Return the monotonic invalidation generation counter. */
  std::uint64_t invalidation_generation() const noexcept;

  /** True if revision or invalidation counters were exhausted. */
  bool exhausted() const noexcept;

  /** Read std::chrono::steady_clock::now() as monotonic nanoseconds. */
  static std::uint64_t now_ns() noexcept;

private:
  bool next_revision() noexcept;
  bool queue_clear() noexcept;
  bool queue_snapshot(std::uint64_t publication_ns);
  static void on_vis_invalidate(void* ctx) noexcept;

  std::string configuration_id_;
  std::unique_ptr<MusicalIntelligenceEngine> engine_;
  std::unique_ptr<VisualizationProcessor> visualizer_;
  std::vector<float> mono_;
  std::optional<float> bpm_;
  std::optional<EventTime> observed_;
  std::optional<PresentationUpdate> pending_;
  std::optional<VisualizationFrame> pending_vis_;
  bool vis_cleared_{false};
  bool published_active_{false};
  std::optional<float> last_published_bpm_;
  std::string last_published_key_;
  std::string last_published_chord_;
  float tempo_multiplier_{1.0f};
  std::uint32_t rate_{};
  std::uint32_t channels_{};
  std::uint64_t silent_frames_{};
  std::uint64_t revision_{};
  std::uint64_t invalidation_generation_{};
  std::uint64_t last_audio_ns_{};
  std::uint64_t last_publish_ns_{};
  bool have_audio_time_{false};
  bool exhausted_{false};
};

} // namespace beatglass
