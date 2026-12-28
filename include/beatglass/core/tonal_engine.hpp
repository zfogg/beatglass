#pragma once

#include "beatglass/core/harmony.hpp"
#include "beatglass/core/results.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beatglass {

/** One analyzed tonal frame with pitch-class chroma, bass chroma, and frame bounds. */
struct TonalFrame {
  /** Source epoch of this analyzed frame. */
  std::uint64_t epoch{};
  /** Nonempty half-open audio frame interval [start_frame, end_frame). */
  std::uint64_t start_frame{}, end_frame{};
  /** L2-normalized 12-bin Harmonic Pitch Class Profile (C=0..B=11). */
  std::array<float, 12> chroma{};
  /** L2-normalized 12-bin low-register bass chroma ([55 Hz, 260 Hz]). */
  std::array<float, 12> bass_chroma{};
  /** Frame RMS energy in [0, 1]. */
  float rms{};
  /** Tonalness weight in [0, 1]; low for silence, broadband noise, or pure percussion. */
  float tonalness{};
};

/** Key estimation outcome with primary key, alternative key, Camelot, and honest uncertainty. */
struct KeyEstimate {
  /** Primary estimated key, or std::nullopt when unknown. */
  std::optional<MusicalKey> key;
  /** Runner-up or relative major/minor alternative key when available. */
  std::optional<MusicalKey> alternative;
  /** Uncalibrated correlation strength of the primary key in [-1, 1]. */
  float strength{};
  /** Separation margin between top-1 and top-2 key correlation scores. */
  float margin{};
  /** Honest uncertainty classification based on duration, correlation, and separation. */
  UncertaintyLevel uncertainty{UncertaintyLevel::unknown};
};

/** Live causal tonal snapshot emitted by TonalEngine after observing mono PCM. */
struct TonalSnapshot {
  /** Source epoch of the current acquisition. */
  std::uint64_t epoch{};
  /** Exclusive observed frame boundary. */
  std::uint64_t observed_through{};
  /** First frame contributing to the rolling key estimate, if any. */
  std::uint64_t key_from{};
  /** Rolling key estimate with Camelot code and uncertainty. */
  KeyEstimate rolling_key;
  /** Track-wide accumulated key estimate (best used after full-file analysis). */
  KeyEstimate track_key;
  /** Current smoothed local chord symbol, or std::nullopt when silent/unknown. */
  std::optional<ChordLabel> current_chord;
  /** Uncalibrated local chord correlation score. */
  float chord_strength{};
  /** Honest uncertainty tier for the current local chord. */
  UncertaintyLevel chord_uncertainty{UncertaintyLevel::unknown};
  /** Bounded rolling chord segments (nonempty half-open intervals) for live UI trails. */
  std::vector<ChordSegment> recent_chords;
  /** Estimated A4 tuning deviation in semitones (clamped to [-0.35, +0.35]). */
  float tuning_offset_semitones{};
};

/** Supported cross-platform KFR-based tonal engine for both live DJ and offline file analysis.
 *
 * Worker-owned and single-threaded; never call on an audio capture callback or GUI thread.
 * Borrows PCM only during process(). All internal buffers and rolling chord histories are
 * bounded. Epoch changes, frame gaps, and explicit discontinuities reset rolling evidence.
 * Offline callers can enable frame recording and run finalize_track_chords() for Viterbi-
 * smoothed timestamped chord segments and full-track key estimation.
 */
class TonalEngine {
public:
  /** Construct a tonal engine at the given sample rate (12 kHz .. 192 kHz).
   * @param sample_rate Source frames per second.
   * @param retain_track_frames Retain frame chroma history for offline Viterbi chord segmentation.
   * @throws std::invalid_argument if sample_rate is outside [12000, 192000].
   */
  explicit TonalEngine(std::uint32_t sample_rate, bool retain_track_frames = false);
  /** Release FFT plans and internal buffers on the owning worker. */
  ~TonalEngine();
  TonalEngine(const TonalEngine&) = delete;
  TonalEngine& operator=(const TonalEngine&) = delete;

  /** Consume finite contiguous mono float PCM and update rolling tonal estimates.
   * @param samples Borrowed mono PCM samples for this call only.
   * @param epoch Nonzero source epoch; a change resets tonal evidence.
   * @param first_frame Frame position of samples[0] within epoch.
   * @param discontinuity Force an evidence reset before processing samples.
   * @throws std::invalid_argument on zero epoch or non-finite samples.
   * @throws std::overflow_error on frame position overflow.
   */
  void process(std::span<const float> samples, std::uint64_t epoch, std::uint64_t first_frame,
               bool discontinuity = false);

  /** Reset all tonal evidence, rolling history, and recorded offline frames. */
  void reset() noexcept;

  /** Return an owned snapshot of current rolling key, track key, chord, and recent segments. */
  TonalSnapshot snapshot() const;

  /** Return the analysis window size in samples for this engine's sample rate. */
  std::size_t window_size() const noexcept;

  /** Return the hop size in samples for this engine's sample rate. */
  std::size_t hop_size() const noexcept;

  /** Run offline Viterbi chord segmentation over all retained track frames.
   * Returns nonempty, non-overlapping half-open ChordSegment intervals covering tonal sections.
   * Empty when retain_track_frames was false or no tonal frames were observed.
   */
  std::vector<ChordSegment> finalize_track_chords(std::uint64_t max_segments = 2048) const;

  /** Return the validated full-track key estimate over all tonal frames observed since reset. */
  KeyEstimate finalize_track_key() const;

  /** Pure helper: classify a 12-bin chroma + bass chroma pair into a KeyEstimate.
   * Optional 24-bin chord weights (0..11 major triads, 12..23 minor triads) resolve
   * relative major/minor ambiguity using tonic and functional chord evidence.
   */
  static KeyEstimate classify_key(const std::array<float, 12>& chroma,
                                  const std::array<float, 12>& bass_chroma,
                                  double tonal_duration_seconds,
                                  bool track_level = false,
                                  const std::array<float, 24>& chord_weights = {}) noexcept;

  /** Pure helper: score all 24 major/minor triads for one frame chroma + bass chroma. */
  static std::array<float, 24> score_chords(const std::array<float, 12>& chroma,
                                            const std::array<float, 12>& bass_chroma,
                                            const std::optional<MusicalKey>& key_prior = std::nullopt) noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace beatglass
