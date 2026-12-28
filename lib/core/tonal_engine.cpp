#include "beatglass/core/tonal_engine.hpp"
#include <kfr/dft.hpp>
#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>

namespace beatglass {
namespace {

// Blended Sha'ath / Temperley / Krumhansl key profiles (C=0 .. B=11) tuned for
// pop, electronic, house, techno, and acoustic music.
constexpr std::array<float, 12> kRawMajorProfile = {
    6.35f, 1.85f, 3.48f, 2.05f, 4.45f, 4.05f, 2.15f, 5.25f, 2.15f, 3.62f, 1.95f, 3.25f};
constexpr std::array<float, 12> kRawMinorProfile = {
    6.35f, 2.10f, 3.50f, 5.15f, 2.10f, 3.65f, 2.15f, 4.95f, 3.95f, 2.35f, 3.65f, 2.85f};

std::array<float, 12> normalize_zero_mean(const std::array<float, 12>& raw) noexcept {
  float mean = 0.0f;
  for (float v : raw) mean += v;
  mean /= 12.0f;
  std::array<float, 12> out{};
  float norm_sq = 0.0f;
  for (std::size_t i = 0; i < 12; ++i) {
    out[i] = raw[i] - mean;
    norm_sq += out[i] * out[i];
  }
  const float inv = norm_sq > 1e-12f ? 1.0f / std::sqrt(norm_sq) : 0.0f;
  for (float& v : out) v *= inv;
  return out;
}

const std::array<float, 12>& major_key_template() noexcept {
  static const auto kTemplate = normalize_zero_mean(kRawMajorProfile);
  return kTemplate;
}

const std::array<float, 12>& minor_key_template() noexcept {
  static const auto kTemplate = normalize_zero_mean(kRawMinorProfile);
  return kTemplate;
}

void l2_normalize(std::array<float, 12>& v) noexcept {
  float sum_sq = 0.0f;
  for (float x : v) sum_sq += x * x;
  if (sum_sq <= 1e-12f) {
    v.fill(0.0f);
    return;
  }
  const float inv = 1.0f / std::sqrt(sum_sq);
  for (float& x : v) x *= inv;
}

// Return whether chord index (0..11 major, 12..23 minor) is diatonic in key.
bool chord_diatonic_in_key(std::size_t chord_idx, const MusicalKey& key) noexcept {
  const int root = static_cast<int>(chord_idx % 12);
  const bool minor_chord = chord_idx >= 12;
  const int rel = (root - static_cast<int>(key.pitch_class) + 12) % 12;
  if (key.mode == MusicalMode::major) {
    // I, IV, V major; ii, iii, vi minor
    if (!minor_chord) return rel == 0 || rel == 5 || rel == 7;
    return rel == 2 || rel == 4 || rel == 9;
  }
  // Natural + harmonic minor: i, iv, v minor; III, VI, VII, V major
  if (minor_chord) return rel == 0 || rel == 5 || rel == 7;
  return rel == 3 || rel == 7 || rel == 8 || rel == 10;
}

constexpr std::size_t kMaxRecentChords = 24;
constexpr std::size_t kMaxRetainedTrackFrames = 131072; // ~1.6 hours at 46 ms hop

} // namespace

KeyEstimate TonalEngine::classify_key(const std::array<float, 12>& raw_chroma,
                                      const std::array<float, 12>& bass_chroma,
                                      double tonal_duration_seconds,
                                      bool track_level,
                                      const std::array<float, 24>& chord_weights) noexcept {
  KeyEstimate out;
  const double min_duration = track_level ? 1.2 : 0.45;
  if (tonal_duration_seconds < min_duration) {
    out.uncertainty = UncertaintyLevel::unknown;
    return out;
  }

  float chroma_energy = 0.0f;
  float chroma_l1 = 0.0f;
  for (float v : raw_chroma) {
    chroma_energy += v * v;
    chroma_l1 += std::max(0.0f, v);
  }
  if (chroma_energy <= 1e-10f || chroma_l1 <= 1e-8f) {
    out.uncertainty = UncertaintyLevel::unknown;
    return out;
  }

  // Measure chroma sparsity (energy share of top 7 diatonic pitch classes):
  // clashing simultaneous keys spread energy across 9-12 pitch classes.
  std::array<float, 12> sorted_c = raw_chroma;
  std::sort(sorted_c.begin(), sorted_c.end(), std::greater<float>());
  float top7_sum = 0.0f;
  for (std::size_t i = 0; i < 7; ++i) top7_sum += std::max(0.0f, sorted_c[i]);
  const float diatonic_concentration = top7_sum / chroma_l1;

  const auto chroma_zm = normalize_zero_mean(raw_chroma);
  float bass_energy = 0.0f;
  for (float v : bass_chroma) bass_energy += v * v;
  const bool has_bass = bass_energy > 1e-8f;
  std::array<float, 12> bass_norm = bass_chroma;
  if (has_bass) l2_normalize(bass_norm);

  float chord_weight_sum = 0.0f;
  for (float w : chord_weights) chord_weight_sum += std::max(0.0f, w);
  const bool has_chords = chord_weight_sum > 1e-6f;
  std::array<float, 24> chord_norm{};
  if (has_chords) {
    for (std::size_t i = 0; i < 24; ++i) {
      chord_norm[i] = std::max(0.0f, chord_weights[i]) / chord_weight_sum;
    }
  }

  const auto& maj_t = major_key_template();
  const auto& min_t = minor_key_template();

  struct ScoredKey {
    std::uint8_t pc{};
    MusicalMode mode{MusicalMode::major};
    float score{-2.0f};
    float raw_corr{-2.0f};
  };
  std::array<ScoredKey, 24> scores{};

  for (std::uint8_t pc = 0; pc < 12; ++pc) {
    float maj_corr = 0.0f;
    float min_corr = 0.0f;
    for (std::size_t i = 0; i < 12; ++i) {
      const float c = chroma_zm[(pc + i) % 12];
      maj_corr += c * maj_t[i];
      min_corr += c * min_t[i];
    }
    float maj_score = maj_corr;
    float min_score = min_corr;

    // Bass tonic + fifth reinforcement resolves relative major/minor (e.g. Am vs C).
    if (has_bass) {
      const float tonic_bass = bass_norm[pc];
      const float fifth_bass = bass_norm[(pc + 7) % 12];
      maj_score += 0.12f * tonic_bass + 0.04f * fifth_bass;
      min_score += 0.14f * tonic_bass + 0.04f * fifth_bass;
    }

    // Functional chord-progression tonicity resolves relative major vs minor
    // (for example Am-F-C-G -> A minor vs C-G-Am-F -> C major).
    if (has_chords) {
      const float maj_tonic = chord_norm[pc];
      const float maj_subdom = chord_norm[(pc + 5) % 12];
      const float maj_dom = chord_norm[(pc + 7) % 12];
      maj_score += 0.56f * maj_tonic + 0.08f * maj_subdom + 0.08f * maj_dom;

      const float min_tonic = chord_norm[12 + pc];
      const float min_subdom = chord_norm[12 + ((pc + 5) % 12)];
      const float min_vi = chord_norm[(pc + 8) % 12];
      const float min_vii = chord_norm[(pc + 10) % 12];
      min_score += 0.72f * min_tonic + 0.10f * min_subdom + 0.08f * min_vi + 0.08f * min_vii;
    }

    scores[pc] = {pc, MusicalMode::major, maj_score, maj_corr};
    scores[12 + pc] = {pc, MusicalMode::minor, min_score, min_corr};
  }

  std::sort(scores.begin(), scores.end(),
            [](const ScoredKey& a, const ScoredKey& b) { return a.score > b.score; });

  const auto& best = scores[0];
  const auto& second = scores[1];
  const float margin = best.score - second.score;

  // Reject flat/atonal/noisy distributions honestly.
  if (!std::isfinite(best.score) || best.raw_corr < 0.30f || diatonic_concentration < 0.64f) {
    out.uncertainty = UncertaintyLevel::unknown;
    return out;
  }

  out.key = make_musical_key(best.pc, best.mode);
  out.alternative = make_musical_key(second.pc, second.mode);
  out.strength = std::clamp(best.raw_corr, 0.0f, 1.0f);
  out.margin = std::max(0.0f, margin);

  if (best.raw_corr < 0.48f || margin < 0.035f || diatonic_concentration < 0.82f) {
    out.uncertainty = UncertaintyLevel::ambiguous;
  } else if (tonal_duration_seconds < (track_level ? 2.5 : 2.2) || best.raw_corr < 0.60f || margin < 0.075f) {
    out.uncertainty = UncertaintyLevel::provisional;
  } else {
    out.uncertainty = UncertaintyLevel::confident;
  }
  return out;
}

std::array<float, 24> TonalEngine::score_chords(const std::array<float, 12>& chroma,
                                                const std::array<float, 12>& bass_chroma,
                                                const std::optional<MusicalKey>& key_prior) noexcept {
  std::array<float, 24> scores{};
  scores.fill(-1.0f);

  float energy = 0.0f;
  for (float v : chroma) energy += v * v;
  if (energy <= 1e-10f) return scores;

  std::array<float, 12> c = chroma;
  l2_normalize(c);
  std::array<float, 12> b = bass_chroma;
  float bass_energy = 0.0f;
  for (float v : b) bass_energy += v * v;
  if (bass_energy > 1e-8f) l2_normalize(b);
  else b.fill(0.0f);

  // Unit-norm major and minor triad templates with mild negative non-chord penalties.
  constexpr std::array<float, 12> kMajorTriad = {
      1.00f, -0.22f, -0.14f, -0.25f, 0.86f, -0.18f, -0.22f, 0.90f, -0.22f, -0.18f, -0.16f, -0.14f};
  constexpr std::array<float, 12> kMinorTriad = {
      1.00f, -0.22f, -0.14f, 0.86f, -0.25f, -0.18f, -0.22f, 0.90f, -0.18f, -0.22f, -0.14f, -0.18f};
  // Normalize positive template weights for consistent score scale (~[0, 1]).
  constexpr float kTriadNorm = 1.60f; // sqrt(1^2 + 0.86^2 + 0.90^2) ~= 1.5967

  for (std::size_t root = 0; root < 12; ++root) {
    float maj = 0.0f;
    float min = 0.0f;
    for (std::size_t interval = 0; interval < 12; ++interval) {
      const float val = c[(root + interval) % 12];
      maj += val * kMajorTriad[interval];
      min += val * kMinorTriad[interval];
    }
    maj /= kTriadNorm;
    min /= kTriadNorm;

    // Bass root reinforcement (crucial for distinguishing Am vs C, Dm vs F, Em vs G).
    const float bass_bonus = 0.22f * b[root] + 0.05f * b[(root + 7) % 12];
    maj += bass_bonus;
    min += bass_bonus;

    if (key_prior) {
      if (chord_diatonic_in_key(root, *key_prior)) maj += 0.045f;
      if (chord_diatonic_in_key(12 + root, *key_prior)) min += 0.045f;
    }

    scores[root] = maj;
    scores[12 + root] = min;
  }
  return scores;
}

struct TonalEngine::Impl {
  std::uint32_t rate{};
  std::size_t win_size{};
  std::size_t hop{};
  bool retain_frames{};

  kfr::dft_plan_real<float> fft_plan;
  kfr::univector<float> hann_window;
  kfr::univector<float> fft_input;
  kfr::univector<kfr::complex<float>> fft_output;
  kfr::univector<kfr::u8> fft_scratch;

  std::vector<float> ring;
  std::size_t used{};
  std::uint64_t epoch{};
  std::uint64_t next_frame{};
  bool started{};

  // Tuning estimation (circular histogram around A4 = 440 Hz).
  double tuning_cos{1.0};
  double tuning_sin{0.0};
  float tuning_offset_semitones{0.0f};

  // Rolling key state (~10 s exponential + bounded deque for fast DJ transition settling).
  struct RollingEntry {
    std::uint64_t start_frame{};
    std::array<float, 12> chroma{};
    std::array<float, 12> bass{};
    int chord_idx{-1};
    float weight{};
  };
  static constexpr std::size_t kRollingWindowFrames = 176; // ~8.2 s at 46 ms hop (~one 4-bar phrase)
  std::deque<RollingEntry> rolling_history;
  int rolling_phrase_anchor_chord{-1};
  std::size_t silent_hops{0};

  // Full-track accumulated key evidence.
  std::array<double, 12> track_chroma_sum{};
  std::array<double, 12> track_bass_sum{};
  std::array<double, 24> track_chord_weights{};
  int first_tonal_chord_idx{-1};
  double track_tonal_seconds{0.0};

  // Live causal chord smoothing state.
  std::array<float, 12> smooth_chroma{};
  std::array<float, 12> smooth_bass{};
  bool has_smooth_chroma{false};
  int active_chord_idx{-1};
  int candidate_chord_idx{-1};
  int candidate_streak{0};
  float active_chord_score{0.0f};
  UncertaintyLevel active_chord_uncertainty{UncertaintyLevel::unknown};
  std::uint64_t active_chord_start_frame{0};
  std::vector<ChordSegment> recent_chords;

  // Retained frames for offline Viterbi segmentation.
  std::vector<TonalFrame> track_frames;

  // Cached latest snapshot values.
  std::uint64_t observed_through{};
  KeyEstimate latest_rolling_key;
  KeyEstimate latest_track_key;

  Impl(std::uint32_t sample_rate, bool retain_track_frames)
      : rate(sample_rate),
        win_size(sample_rate >= 64000 ? 16384 : 8192),
        hop(sample_rate >= 64000 ? 4096 : 2048),
        retain_frames(retain_track_frames),
        fft_plan(win_size, kfr::dft_pack_format::CCs),
        hann_window(win_size),
        fft_input(win_size),
        fft_output(fft_plan.complex_size()),
        fft_scratch(fft_plan.temp_size),
        ring(win_size, 0.0f) {
    for (std::size_t i = 0; i < win_size; ++i) {
      hann_window[i] = static_cast<float>(
          0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) /
                               static_cast<double>(win_size - 1)));
    }
  }

  void clear_evidence() noexcept {
    used = 0;
    tuning_cos = 1.0;
    tuning_sin = 0.0;
    tuning_offset_semitones = 0.0f;
    rolling_history.clear();
    rolling_phrase_anchor_chord = -1;
    silent_hops = 0;
    track_chroma_sum.fill(0.0);
    track_bass_sum.fill(0.0);
    track_chord_weights.fill(0.0);
    first_tonal_chord_idx = -1;
    track_tonal_seconds = 0.0;
    smooth_chroma.fill(0.0f);
    smooth_bass.fill(0.0f);
    has_smooth_chroma = false;
    active_chord_idx = -1;
    candidate_chord_idx = -1;
    candidate_streak = 0;
    active_chord_score = 0.0f;
    active_chord_uncertainty = UncertaintyLevel::unknown;
    active_chord_start_frame = 0;
    recent_chords.clear();
    track_frames.clear();
    latest_rolling_key = {};
    latest_track_key = {};
    observed_through = 0;
  }

  void push_or_extend_recent_chord(int chord_idx, float score,
                                   std::uint64_t frame_start, std::uint64_t frame_end) {
    if (chord_idx < 0 || frame_end <= frame_start) return;
    const auto root = static_cast<std::uint8_t>(chord_idx % 12);
    const auto quality = chord_idx < 12 ? MusicalMode::major : MusicalMode::minor;
    const std::string sym = chord_symbol(root, quality);
    if (!recent_chords.empty() && recent_chords.back().start.epoch == epoch &&
        recent_chords.back().chord.label == sym &&
        recent_chords.back().end.frame >= frame_start) {
      recent_chords.back().end.frame = frame_end;
      recent_chords.back().chord.score = 0.7f * recent_chords.back().chord.score + 0.3f * score;
    } else {
      ChordSegment seg;
      seg.start = EventTime{epoch, frame_start};
      seg.end = EventTime{epoch, frame_end};
      seg.chord = Candidate{sym, score};
      recent_chords.push_back(std::move(seg));
      if (recent_chords.size() > kMaxRecentChords) {
        recent_chords.erase(recent_chords.begin());
      }
    }
  }

  void analyze_window(std::uint64_t boundary) {
    observed_through = boundary;
    const std::uint64_t frame_start = boundary - win_size;
    const double hop_seconds = static_cast<double>(hop) / static_cast<double>(rate);

    double power_sum = 0.0;
    for (std::size_t i = 0; i < win_size; ++i) {
      const float s = ring[i];
      power_sum += static_cast<double>(s) * static_cast<double>(s);
      fft_input[i] = s * hann_window[i];
    }
    const float rms = static_cast<float>(std::sqrt(power_sum / static_cast<double>(win_size)));

    if (rms < 1.5e-4f) {
      // Silence: decay smooth chroma, clear rolling key after >= 1.0 s of silence,
      // and emit a silent frame for offline segmentation.
      ++silent_hops;
      has_smooth_chroma = false;
      active_chord_idx = -1;
      candidate_chord_idx = -1;
      candidate_streak = 0;
      active_chord_score = 0.0f;
      active_chord_uncertainty = UncertaintyLevel::unknown;
      if (static_cast<double>(silent_hops) * hop_seconds >= 0.95) {
        rolling_history.clear();
        rolling_phrase_anchor_chord = -1;
        latest_rolling_key = KeyEstimate{};
      }
      if (retain_frames && track_frames.size() < kMaxRetainedTrackFrames) {
        TonalFrame tf{};
        tf.epoch = epoch;
        tf.start_frame = frame_start;
        tf.end_frame = boundary;
        tf.rms = rms;
        tf.tonalness = 0.0f;
        track_frames.push_back(tf);
      }
      return;
    }
    silent_hops = 0;

    fft_plan.execute(fft_output, fft_input, fft_scratch.data());
    const std::size_t num_bins = win_size / 2 + 1;
    const double bin_hz = static_cast<double>(rate) / static_cast<double>(win_size);

    const std::size_t min_bin = std::max<std::size_t>(
        2, static_cast<std::size_t>(std::floor(55.0 / bin_hz)));
    const std::size_t max_bin = std::min<std::size_t>(
        num_bins - 2, static_cast<std::size_t>(std::ceil(4200.0 / bin_hz)));
    if (min_bin >= max_bin) return;

    // Compute magnitude spectrum and spectral flatness in [80 Hz, 3500 Hz] for noise/drum gating.
    std::vector<float> mag(max_bin + 2, 0.0f);
    double log_power_sum = 0.0;
    double lin_power_sum = 0.0;
    std::size_t flat_count = 0;
    const std::size_t flat_min = std::max<std::size_t>(min_bin, static_cast<std::size_t>(80.0 / bin_hz));
    const std::size_t flat_max = std::min<std::size_t>(max_bin, static_cast<std::size_t>(3500.0 / bin_hz));

    for (std::size_t k = min_bin - 1; k <= max_bin + 1; ++k) {
      const float m = std::abs(fft_output[k]);
      mag[k] = m;
      if (k >= flat_min && k <= flat_max) {
        const double p = static_cast<double>(m) * static_cast<double>(m) + 1e-18;
        log_power_sum += std::log(p);
        lin_power_sum += p;
        ++flat_count;
      }
    }

    float spectral_flatness = 1.0f;
    if (flat_count > 0 && lin_power_sum > 1e-18) {
      const double geom = std::exp(log_power_sum / static_cast<double>(flat_count));
      const double arith = lin_power_sum / static_cast<double>(flat_count);
      spectral_flatness = static_cast<float>(std::clamp(geom / arith, 0.0, 1.0));
    }
    // Tonal music has low spectral flatness (typically < 0.15); noise/unpitched percussion > 0.35.
    const float tonalness = std::clamp((0.42f - spectral_flatness) / 0.36f, 0.0f, 1.0f);

    // Extract local spectral peaks with quadratic log-magnitude interpolation.
    struct Peak {
      double freq{};
      float amp{};
    };
    std::vector<Peak> peaks;
    peaks.reserve(64);
    const float mean_mag = flat_count > 0
        ? static_cast<float>(std::sqrt(lin_power_sum / static_cast<double>(flat_count)))
        : 0.0f;
    const float peak_floor = mean_mag * 1.6f;

    for (std::size_t k = min_bin; k <= max_bin; ++k) {
      const float m = mag[k];
      if (m <= peak_floor || m < mag[k - 1] || m < mag[k + 1]) continue;
      const double lm = std::log(static_cast<double>(m) + 1e-12);
      const double lp = std::log(static_cast<double>(mag[k - 1]) + 1e-12);
      const double ln = std::log(static_cast<double>(mag[k + 1]) + 1e-12);
      const double denom = lp - 2.0 * lm + ln;
      double delta = 0.0;
      if (std::abs(denom) > 1e-12) {
        delta = std::clamp(0.5 * (lp - ln) / denom, -0.5, 0.5);
      }
      const double freq = (static_cast<double>(k) + delta) * bin_hz;
      if (freq >= 55.0 && freq <= 4200.0) {
        peaks.push_back({freq, m});
      }
    }

    if (peaks.size() > 48) {
      std::partial_sort(peaks.begin(), peaks.begin() + 48, peaks.end(),
                        [](const Peak& a, const Peak& b) { return a.amp > b.amp; });
      peaks.resize(48);
    }

    // Update slow circular tuning deviation estimator from strong mid-register peaks.
    if (tonalness > 0.25f) {
      double frame_cos = 0.0;
      double frame_sin = 0.0;
      double weight_sum = 0.0;
      for (const auto& pk : peaks) {
        if (pk.freq < 130.0 || pk.freq > 2000.0) continue;
        const double midi = 69.0 + 12.0 * std::log2(pk.freq / 440.0);
        const double frac = midi - std::round(midi); // [-0.5, 0.5] semitones
        const double angle = 2.0 * std::numbers::pi * frac;
        const double w = static_cast<double>(pk.amp);
        frame_cos += w * std::cos(angle);
        frame_sin += w * std::sin(angle);
        weight_sum += w;
      }
      if (weight_sum > 1e-9) {
        constexpr double decay = 0.96;
        tuning_cos = decay * tuning_cos + (1.0 - decay) * (frame_cos / weight_sum);
        tuning_sin = decay * tuning_sin + (1.0 - decay) * (frame_sin / weight_sum);
        const double raw_semitones = std::atan2(tuning_sin, tuning_cos) / (2.0 * std::numbers::pi);
        tuning_offset_semitones = static_cast<float>(std::clamp(raw_semitones, -0.35, 0.35));
      }
    }

    // Map peaks onto 12-bin HPCP chroma and 12-bin bass chroma.
    std::array<float, 12> chroma{};
    std::array<float, 12> bass_chroma{};
    int mid_register_peaks = 0;
    for (const auto& pk : peaks) {
      if (pk.freq >= 180.0 && pk.freq <= 2400.0) ++mid_register_peaks;
      const double midi = 69.0 + 12.0 * std::log2(pk.freq / 440.0) - static_cast<double>(tuning_offset_semitones);
      const double nearest = std::round(midi);
      const double dev = std::abs(midi - nearest);
      if (dev > 0.45) continue;
      const double cos_w = std::cos(std::numbers::pi * dev);
      const float shape_w = static_cast<float>(cos_w * cos_w);
      // Taper very high overtones so cymbals/hi-hats don't swamp harmony.
      const float band_w = pk.freq > 2200.0
          ? static_cast<float>(std::clamp((4200.0 - pk.freq) / 2000.0, 0.15, 1.0))
          : 1.0f;
      const float energy_w = std::pow(pk.amp, 1.35f) * shape_w * band_w;
      const int pc = ((static_cast<int>(nearest) % 12) + 12) % 12;
      chroma[static_cast<std::size_t>(pc)] += energy_w;
      if (pk.freq >= 55.0 && pk.freq <= 265.0) {
        bass_chroma[static_cast<std::size_t>(pc)] += energy_w;
      }
    }

    l2_normalize(chroma);
    l2_normalize(bass_chroma);

    // Pure kick/snare/hi-hat percussion lacks sustained multi-peak harmonic content in [180, 2400] Hz.
    const float effective_tonalness = (mid_register_peaks < 2) ? 0.0f : tonalness;

    if (retain_frames && track_frames.size() < kMaxRetainedTrackFrames) {
      TonalFrame tf;
      tf.epoch = epoch;
      tf.start_frame = frame_start;
      tf.end_frame = boundary;
      tf.chroma = chroma;
      tf.bass_chroma = bass_chroma;
      tf.rms = rms;
      tf.tonalness = effective_tonalness;
      track_frames.push_back(tf);
    }

    // Gate non-tonal frames (pure kick/snare/hi-hat/noise) out of key & chord updates.
    const float frame_weight = effective_tonalness * std::min(1.0f, rms * 12.0f);
    if (effective_tonalness < 0.22f || frame_weight < 1e-4f) {
      active_chord_uncertainty = UncertaintyLevel::unknown;
      return;
    }

    // Estimate raw frame chord (without key prior) to feed functional tonicity into key detection.
    const auto raw_chord_scores = score_chords(chroma, bass_chroma, std::nullopt);
    int frame_chord_idx = -1;
    float frame_chord_best = -2.0f;
    for (int i = 0; i < 24; ++i) {
      if (raw_chord_scores[static_cast<std::size_t>(i)] > frame_chord_best) {
        frame_chord_best = raw_chord_scores[static_cast<std::size_t>(i)];
        frame_chord_idx = i;
      }
    }
    if (frame_chord_best < 0.36f) frame_chord_idx = -1;

    // Accumulate full-track chroma & chord weights (with opening phrase-anchor weight).
    for (std::size_t i = 0; i < 12; ++i) {
      track_chroma_sum[i] += static_cast<double>(chroma[i]) * static_cast<double>(frame_weight);
      track_bass_sum[i] += static_cast<double>(bass_chroma[i]) * static_cast<double>(frame_weight);
    }
    if (frame_chord_idx >= 0) {
      if (first_tonal_chord_idx < 0 && track_tonal_seconds >= 0.15) {
        first_tonal_chord_idx = frame_chord_idx;
      }
      const double anchor_boost = (track_tonal_seconds < 2.2) ? 2.2 : 1.0;
      track_chord_weights[static_cast<std::size_t>(frame_chord_idx)] +=
          static_cast<double>(frame_weight) * anchor_boost;
    }
    track_tonal_seconds += hop_seconds * static_cast<double>(effective_tonalness);

    // Update rolling window for responsive DJ transitions while keeping a full
    // ~8-second 4-bar phrase balanced so bar 4 does not override bar 1's tonic.
    if (rolling_history.size() >= kRollingWindowFrames) {
      rolling_history.pop_front();
    }
    rolling_history.push_back({frame_start, chroma, bass_chroma, frame_chord_idx, frame_weight});

    // Compute short-window (~1.6s) chroma to detect clashing crossfades and sharp track cuts.
    constexpr std::size_t kShortFrames = 36;
    std::array<float, 12> short_c{};
    float short_l1 = 0.0f;
    const std::size_t short_begin = rolling_history.size() > kShortFrames
        ? rolling_history.size() - kShortFrames : 0;
    for (std::size_t idx = short_begin; idx < rolling_history.size(); ++idx) {
      const float w = rolling_history[idx].weight;
      for (std::size_t pc = 0; pc < 12; ++pc) {
        short_c[pc] += rolling_history[idx].chroma[pc] * w;
      }
    }
    for (float v : short_c) short_l1 += std::max(0.0f, v);
    float short_diatonic_conc = 1.0f;
    if (short_l1 > 1e-6f) {
      std::array<float, 12> sorted_short = short_c;
      std::sort(sorted_short.begin(), sorted_short.end(), std::greater<float>());
      float top7 = 0.0f;
      for (std::size_t i = 0; i < 7; ++i) top7 += std::max(0.0f, sorted_short[i]);
      short_diatonic_conc = top7 / short_l1;
    }

    // Prune stale pre-cut frames ONLY on a genuine chromatic key/scale change (never on
    // in-key chord pairs like Am-F -> C-G whose union stays >90% inside one 7-note scale).
    constexpr std::size_t kCutFrames = 70;
    if (rolling_history.size() > kCutFrames * 2 && short_diatonic_conc >= 0.84f) {
      std::array<float, 12> new_c{};
      std::array<float, 12> old_c{};
      const std::size_t split = rolling_history.size() - kCutFrames;
      for (std::size_t idx = 0; idx < split; ++idx) {
        const float w = rolling_history[idx].weight;
        for (std::size_t pc = 0; pc < 12; ++pc) old_c[pc] += rolling_history[idx].chroma[pc] * w;
      }
      for (std::size_t idx = split; idx < rolling_history.size(); ++idx) {
        const float w = rolling_history[idx].weight;
        for (std::size_t pc = 0; pc < 12; ++pc) new_c[pc] += rolling_history[idx].chroma[pc] * w;
      }
      l2_normalize(new_c);
      l2_normalize(old_c);
      std::array<float, 12> union_c{};
      float union_l1 = 0.0f;
      float sim = 0.0f;
      for (std::size_t pc = 0; pc < 12; ++pc) {
        sim += new_c[pc] * old_c[pc];
        union_c[pc] = new_c[pc] + old_c[pc];
        union_l1 += union_c[pc];
      }
      std::sort(union_c.begin(), union_c.end(), std::greater<float>());
      float union_top7 = 0.0f;
      for (std::size_t i = 0; i < 7; ++i) union_top7 += union_c[i];
      const float union_diatonic = union_l1 > 1e-6f ? (union_top7 / union_l1) : 1.0f;
      if (sim < 0.55f && union_diatonic < 0.84f) {
        while (rolling_history.size() > kCutFrames) {
          rolling_history.pop_front();
        }
        rolling_phrase_anchor_chord = -1;
      }
    }

    // Anchor on the first sustained tonal chord after fresh start or silence reset.
    if (rolling_phrase_anchor_chord < 0 && frame_chord_idx >= 0 && rolling_history.size() <= 16 &&
        rolling_history.size() >= 5) {
      int agree = 0;
      for (std::size_t k = rolling_history.size() - 5; k < rolling_history.size(); ++k) {
        if (rolling_history[k].chord_idx == frame_chord_idx) ++agree;
      }
      if (agree >= 4) {
        rolling_phrase_anchor_chord = frame_chord_idx;
      }
    }

    std::array<float, 12> rolling_c{};
    std::array<float, 12> rolling_b{};
    std::array<float, 24> rolling_chords{};
    std::array<float, 24> raw_chord_counts{};
    double rolling_tonal_sec = 0.0;
    const std::size_t n_hist = rolling_history.size();
    std::vector<int> stable_seq;
    stable_seq.reserve(16);
    int run_chord = -1;
    int run_len = 0;

    // First pass: measure per-chord occupancy so a partial-loop window (e.g. 1.3 phrases)
    // cannot double-count bars 3-4 over bar 1 in chroma, bass, or chord histograms.
    for (std::size_t idx = 0; idx < n_hist; ++idx) {
      const int cidx = rolling_history[idx].chord_idx;
      if (cidx >= 0) raw_chord_counts[static_cast<std::size_t>(cidx)] += rolling_history[idx].weight;
    }
    float nonzero_sum = 0.0f;
    int nonzero_cnt = 0;
    for (float c : raw_chord_counts) {
      if (c > 1e-4f) {
        nonzero_sum += c;
        ++nonzero_cnt;
      }
    }
    const float target_chord_cap = nonzero_cnt > 0 ? (1.15f * nonzero_sum / static_cast<float>(nonzero_cnt)) : 1.0f;

    for (std::size_t idx = 0; idx < n_hist; ++idx) {
      const double age = static_cast<double>(n_hist - 1 - idx);
      const float recency = static_cast<float>(std::exp(-age / 260.0));
      float w = rolling_history[idx].weight * recency;
      const int cidx = rolling_history[idx].chord_idx;
      if (cidx >= 0) {
        const float occ = raw_chord_counts[static_cast<std::size_t>(cidx)];
        if (occ > target_chord_cap) {
          w *= (target_chord_cap / occ);
        }
        rolling_chords[static_cast<std::size_t>(cidx)] += w;
        if (cidx == run_chord) {
          ++run_len;
        } else {
          if (run_len >= 5 && run_chord >= 0 &&
              (stable_seq.empty() || stable_seq.back() != run_chord)) {
            stable_seq.push_back(run_chord);
          }
          run_chord = cidx;
          run_len = 1;
        }
      }
      for (std::size_t pc = 0; pc < 12; ++pc) {
        rolling_c[pc] += rolling_history[idx].chroma[pc] * w;
        rolling_b[pc] += rolling_history[idx].bass[pc] * w;
      }
      rolling_tonal_sec += hop_seconds;
    }
    if (run_len >= 5 && run_chord >= 0 && (stable_seq.empty() || stable_seq.back() != run_chord)) {
      stable_seq.push_back(run_chord);
    }

    float total_cw = 0.0f;
    for (float v : rolling_chords) total_cw += v;

    // Harmonic grammar disambiguation (works mid-track without knowing bar 1):
    // Distinguish Aeolian minor loops (bVII -> i -> bVI and i -> bVI -> bIII, e.g. Am->F->C->G,
    // Em->C->G->D, Dm->Bb->F->C) from major progressions (I -> V -> IV and I -> V -> vi).
    if (total_cw > 1e-6f && stable_seq.size() >= 3) {
      for (std::size_t i = 0; i + 2 < stable_seq.size(); ++i) {
        const int a = stable_seq[i];
        const int b = stable_seq[i + 1];
        const int c = stable_seq[i + 2];
        // Aeolian minor signature 1: major bVII -> minor i -> major bVI
        if (a < 12 && b >= 12 && c < 12) {
          const int tonic_pc = b - 12;
          if (a == (tonic_pc + 10) % 12 && c == (tonic_pc + 8) % 12) {
            rolling_chords[static_cast<std::size_t>(b)] += 0.35f * total_cw;
          }
        }
        // Aeolian minor signature 2: minor i -> major bVI -> major bIII
        if (a >= 12 && b < 12 && c < 12) {
          const int tonic_pc = a - 12;
          if (b == (tonic_pc + 8) % 12 && c == (tonic_pc + 3) % 12) {
            rolling_chords[static_cast<std::size_t>(a)] += 0.35f * total_cw;
          }
        }
        // Major progression signature: major I -> major V -> major IV (e.g. F# -> C# -> B)
        if (a < 12 && b < 12 && c < 12) {
          const int tonic_pc = a;
          if (b == (tonic_pc + 7) % 12 && c == (tonic_pc + 5) % 12) {
            rolling_chords[static_cast<std::size_t>(a)] += 0.35f * total_cw;
          }
        }
      }
    }

    // If a fresh-start/post-silence phrase anchor is still active, reinforce it.
    if (rolling_phrase_anchor_chord >= 0 && total_cw > 1e-6f) {
      const auto aidx = static_cast<std::size_t>(rolling_phrase_anchor_chord);
      if (rolling_chords[aidx] >= 0.08f * total_cw) {
        rolling_chords[aidx] *= 1.85f;
      } else {
        rolling_phrase_anchor_chord = -1;
      }
    }
    l2_normalize(rolling_c);
    l2_normalize(rolling_b);

    latest_rolling_key = classify_key(rolling_c, rolling_b, rolling_tonal_sec, false, rolling_chords);
    // Honest mid-mix uncertainty: if the latest ~1.6s contains simultaneous clashing keys
    // (energy spread outside any 7-note diatonic set), downgrade rolling key to ambiguous.
    if (rolling_history.size() >= kShortFrames && short_diatonic_conc < 0.78f &&
        latest_rolling_key.uncertainty != UncertaintyLevel::unknown) {
      latest_rolling_key.uncertainty = UncertaintyLevel::ambiguous;
    }

    std::array<float, 12> track_c{};
    std::array<float, 12> track_b{};
    std::array<float, 24> track_cw{};
    for (std::size_t i = 0; i < 12; ++i) {
      track_c[i] = static_cast<float>(track_chroma_sum[i]);
      track_b[i] = static_cast<float>(track_bass_sum[i]);
    }
    for (std::size_t i = 0; i < 24; ++i) {
      track_cw[i] = static_cast<float>(track_chord_weights[i]);
    }
    if (first_tonal_chord_idx >= 0) {
      track_cw[static_cast<std::size_t>(first_tonal_chord_idx)] *= 1.35f;
    }
    l2_normalize(track_c);
    l2_normalize(track_b);
    latest_track_key = classify_key(track_c, track_b, track_tonal_seconds, true, track_cw);

    // Causal live chord smoothing (~110 ms EMA + persistence hysteresis).
    constexpr float kChordAlpha = 0.40f;
    if (!has_smooth_chroma) {
      smooth_chroma = chroma;
      smooth_bass = bass_chroma;
      has_smooth_chroma = true;
    } else {
      for (std::size_t i = 0; i < 12; ++i) {
        smooth_chroma[i] = (1.0f - kChordAlpha) * smooth_chroma[i] + kChordAlpha * chroma[i];
        smooth_bass[i] = (1.0f - kChordAlpha) * smooth_bass[i] + kChordAlpha * bass_chroma[i];
      }
    }

    const std::optional<MusicalKey> key_prior =
        (latest_rolling_key.uncertainty == UncertaintyLevel::confident ||
         latest_rolling_key.uncertainty == UncertaintyLevel::provisional)
            ? latest_rolling_key.key
            : std::nullopt;
    const auto chord_scores = score_chords(smooth_chroma, smooth_bass, key_prior);

    int best_idx = -1;
    float best_score = -2.0f;
    float second_score = -2.0f;
    for (int i = 0; i < 24; ++i) {
      const float s = chord_scores[static_cast<std::size_t>(i)];
      if (s > best_score) {
        second_score = best_score;
        best_score = s;
        best_idx = i;
      } else if (s > second_score) {
        second_score = s;
      }
    }

    const float chord_margin = best_score - second_score;
    if (best_idx < 0 || best_score < 0.34f) {
      active_chord_uncertainty = UncertaintyLevel::unknown;
      return;
    }

    const UncertaintyLevel frame_unc =
        (best_score < 0.48f || chord_margin < 0.045f)
            ? UncertaintyLevel::ambiguous
            : (best_score < 0.64f || chord_margin < 0.10f)
                  ? UncertaintyLevel::provisional
                  : UncertaintyLevel::confident;

    if (active_chord_idx < 0) {
      active_chord_idx = best_idx;
      active_chord_score = std::clamp(best_score, 0.0f, 1.0f);
      active_chord_uncertainty = frame_unc;
      active_chord_start_frame = frame_start;
      candidate_chord_idx = best_idx;
      candidate_streak = 1;
      push_or_extend_recent_chord(active_chord_idx, active_chord_score, frame_start, boundary);
    } else if (best_idx == active_chord_idx) {
      candidate_chord_idx = best_idx;
      candidate_streak = 0;
      active_chord_score = std::clamp(best_score, 0.0f, 1.0f);
      active_chord_uncertainty = frame_unc;
      push_or_extend_recent_chord(active_chord_idx, active_chord_score, frame_start, boundary);
    } else {
      if (best_idx == candidate_chord_idx) {
        ++candidate_streak;
      } else {
        candidate_chord_idx = best_idx;
        candidate_streak = 1;
      }
      // Fast switch (2 frames ~92ms) when new chord has strong margin, else 3 frames (~138ms).
      const int required_streak = (chord_margin >= 0.16f && best_score >= 0.55f) ? 2 : 3;
      if (candidate_streak >= required_streak) {
        const std::uint64_t switch_start = boundary > static_cast<std::uint64_t>(candidate_streak) * hop
            ? boundary - static_cast<std::uint64_t>(candidate_streak) * hop
            : frame_start;
        active_chord_idx = best_idx;
        active_chord_score = std::clamp(best_score, 0.0f, 1.0f);
        active_chord_uncertainty = frame_unc;
        active_chord_start_frame = switch_start;
        candidate_streak = 0;
        push_or_extend_recent_chord(active_chord_idx, active_chord_score, switch_start, boundary);
      } else {
        push_or_extend_recent_chord(active_chord_idx, active_chord_score, frame_start, boundary);
      }
    }
  }
};

TonalEngine::TonalEngine(std::uint32_t sample_rate, bool retain_track_frames) {
  if (sample_rate < 12000 || sample_rate > 192000) {
    throw std::invalid_argument("TonalEngine sample rate must be in [12000, 192000] Hz");
  }
  impl_ = std::make_unique<Impl>(sample_rate, retain_track_frames);
}

TonalEngine::~TonalEngine() = default;

void TonalEngine::process(std::span<const float> samples, std::uint64_t epoch,
                          std::uint64_t first_frame, bool discontinuity) {
  auto& s = *impl_;
  if (epoch == 0) {
    s.clear_evidence();
    s.started = false;
    throw std::invalid_argument("TonalEngine requires a nonzero epoch");
  }
  if (samples.size() > std::numeric_limits<std::uint64_t>::max() - first_frame) {
    s.clear_evidence();
    s.started = false;
    throw std::overflow_error("TonalEngine frame position overflow");
  }
  if (!std::all_of(samples.begin(), samples.end(), [](float x) { return std::isfinite(x); })) {
    s.clear_evidence();
    s.started = false;
    throw std::invalid_argument("TonalEngine received non-finite PCM");
  }

  if (s.started && (discontinuity || s.epoch != epoch || s.next_frame != first_frame)) {
    s.clear_evidence();
  }
  s.started = true;
  s.epoch = epoch;

  for (std::size_t i = 0; i < samples.size(); ++i) {
    s.ring[s.used++] = samples[i];
    if (s.used == s.win_size) {
      s.analyze_window(first_frame + i + 1);
      std::move(s.ring.begin() + static_cast<std::ptrdiff_t>(s.hop), s.ring.end(), s.ring.begin());
      s.used = s.win_size - s.hop;
    }
  }
  s.next_frame = first_frame + samples.size();
}

void TonalEngine::reset() noexcept {
  impl_->clear_evidence();
  impl_->started = false;
}

TonalSnapshot TonalEngine::snapshot() const {
  const auto& s = *impl_;
  TonalSnapshot out;
  out.epoch = s.epoch;
  out.observed_through = s.observed_through;
  out.key_from = s.rolling_history.empty() ? 0 : s.rolling_history.front().start_frame;
  out.rolling_key = s.latest_rolling_key;
  out.track_key = s.latest_track_key;
  if (s.active_chord_idx >= 0) {
    out.current_chord = make_chord_label(
        static_cast<std::uint8_t>(s.active_chord_idx % 12),
        s.active_chord_idx < 12 ? MusicalMode::major : MusicalMode::minor);
    out.chord_strength = s.active_chord_score;
    out.chord_uncertainty = s.active_chord_uncertainty;
  }
  out.recent_chords = s.recent_chords;
  out.tuning_offset_semitones = s.tuning_offset_semitones;
  return out;
}

std::size_t TonalEngine::window_size() const noexcept { return impl_->win_size; }
std::size_t TonalEngine::hop_size() const noexcept { return impl_->hop; }

KeyEstimate TonalEngine::finalize_track_key() const {
  return impl_->latest_track_key;
}

std::vector<ChordSegment> TonalEngine::finalize_track_chords(std::uint64_t max_segments) const {
  const auto& s = *impl_;
  if (!s.retain_frames || s.track_frames.empty() || max_segments == 0) return {};

  const std::size_t T = s.track_frames.size();
  constexpr std::size_t kStates = 25; // 0..11 major, 12..23 minor, 24 = NoChord
  constexpr std::size_t kNoChord = 24;
  constexpr float kSwitchPenalty = 1.65f;

  const std::optional<MusicalKey> key_prior =
      (s.latest_track_key.uncertainty == UncertaintyLevel::confident ||
       s.latest_track_key.uncertainty == UncertaintyLevel::provisional)
          ? s.latest_track_key.key
          : std::nullopt;

  std::vector<std::array<std::uint8_t, kStates>> backptr(T);
  std::array<float, kStates> prev{};
  std::array<float, kStates> curr{};
  std::vector<float> frame_best_score(T, 0.0f);

  for (std::size_t t = 0; t < T; ++t) {
    const auto& tf = s.track_frames[t];
    std::array<float, kStates> emit{};
    if (tf.tonalness < 0.18f || tf.rms < 1.5e-4f) {
      emit.fill(-2.0f);
      emit[kNoChord] = 0.8f;
      frame_best_score[t] = 0.0f;
    } else {
      const auto cs = score_chords(tf.chroma, tf.bass_chroma, key_prior);
      float best_c = -2.0f;
      for (std::size_t st = 0; st < 24; ++st) {
        emit[st] = cs[st];
        if (cs[st] > best_c) best_c = cs[st];
      }
      emit[kNoChord] = best_c < 0.34f ? 0.55f : 0.28f;
      frame_best_score[t] = std::clamp(best_c, 0.0f, 1.0f);
    }

    if (t == 0) {
      prev = emit;
      backptr[0].fill(0);
      continue;
    }

    for (std::size_t st = 0; st < kStates; ++st) {
      float best_val = -1e30f;
      std::uint8_t best_prev = 0;
      for (std::size_t p = 0; p < kStates; ++p) {
        const float penalty = (p == st) ? 0.0f : kSwitchPenalty;
        const float cand = prev[p] - penalty;
        if (cand > best_val) {
          best_val = cand;
          best_prev = static_cast<std::uint8_t>(p);
        }
      }
      curr[st] = best_val + emit[st];
      backptr[t][st] = best_prev;
    }
    prev = curr;
  }

  // Backtrack optimal chord state path.
  std::vector<std::uint8_t> path(T, static_cast<std::uint8_t>(kNoChord));
  std::uint8_t best_last = 0;
  float best_final = prev[0];
  for (std::size_t st = 1; st < kStates; ++st) {
    if (prev[st] > best_final) {
      best_final = prev[st];
      best_last = static_cast<std::uint8_t>(st);
    }
  }
  path[T - 1] = best_last;
  for (std::size_t t = T - 1; t > 0; --t) {
    path[t - 1] = backptr[t][path[t]];
  }

  // Collapse consecutive equal states into non-overlapping half-open segments.
  struct RawSeg {
    std::uint8_t state{};
    std::uint64_t start_frame{};
    std::uint64_t end_frame{};
    double score_sum{};
    std::size_t count{};
  };
  std::vector<RawSeg> raw;
  for (std::size_t t = 0; t < T; ++t) {
    const std::uint64_t seg_start = (t == 0) ? s.track_frames[t].start_frame : s.track_frames[t - 1].end_frame;
    const std::uint64_t seg_end = s.track_frames[t].end_frame;
    const std::uint64_t eff_start = std::min(seg_start, seg_end > 0 ? seg_end - 1 : 0);
    if (!raw.empty() && raw.back().state == path[t]) {
      raw.back().end_frame = seg_end;
      raw.back().score_sum += frame_best_score[t];
      ++raw.back().count;
    } else {
      raw.push_back({path[t], eff_start, seg_end, frame_best_score[t], 1});
    }
  }

  // Merge transient micro-segments shorter than 0.35 seconds into neighbors.
  const std::uint64_t min_frames = static_cast<std::uint64_t>(0.35 * static_cast<double>(s.rate));
  bool changed = true;
  while (changed && raw.size() > 1) {
    changed = false;
    for (std::size_t i = 0; i < raw.size(); ++i) {
      if (raw[i].end_frame - raw[i].start_frame >= min_frames) continue;
      if (i > 0 && i + 1 < raw.size() && raw[i - 1].state == raw[i + 1].state) {
        raw[i - 1].end_frame = raw[i + 1].end_frame;
        raw[i - 1].score_sum += raw[i + 1].score_sum;
        raw[i - 1].count += raw[i + 1].count;
        raw.erase(raw.begin() + static_cast<std::ptrdiff_t>(i),
                  raw.begin() + static_cast<std::ptrdiff_t>(i + 2));
        changed = true;
        break;
      }
      if (i > 0) {
        raw[i - 1].end_frame = raw[i].end_frame;
        raw.erase(raw.begin() + static_cast<std::ptrdiff_t>(i));
        changed = true;
        break;
      }
      if (i + 1 < raw.size()) {
        raw[i + 1].start_frame = raw[i].start_frame;
        raw.erase(raw.begin() + static_cast<std::ptrdiff_t>(i));
        changed = true;
        break;
      }
    }
  }

  std::vector<ChordSegment> segments;
  segments.reserve(std::min<std::size_t>(raw.size(), static_cast<std::size_t>(max_segments)));
  for (const auto& r : raw) {
    if (r.state >= 24 || r.end_frame <= r.start_frame) continue;
    const auto root = static_cast<std::uint8_t>(r.state % 12);
    const auto quality = r.state < 12 ? MusicalMode::major : MusicalMode::minor;
    const float avg_score = r.count > 0 ? static_cast<float>(r.score_sum / static_cast<double>(r.count)) : 0.0f;
    ChordSegment seg;
    seg.start = EventTime{s.epoch, r.start_frame};
    seg.end = EventTime{s.epoch, r.end_frame};
    seg.chord = Candidate{chord_symbol(root, quality), std::clamp(avg_score, 0.0f, 1.0f)};
    if (!segments.empty() && segments.back().chord.label == seg.chord.label &&
        segments.back().end.frame == seg.start.frame) {
      segments.back().end = seg.end;
      segments.back().chord.score = 0.5f * (segments.back().chord.score + seg.chord.score);
    } else {
      if (segments.size() >= max_segments) break;
      segments.push_back(std::move(seg));
    }
  }
  return segments;
}

} // namespace beatglass
