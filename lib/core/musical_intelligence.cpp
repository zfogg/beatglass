#include "beatglass/core/musical_intelligence.hpp"
#include <kfr/dft.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>

namespace beatglass {
namespace {

constexpr float kMinBpm = 60.0f;
constexpr float kMaxBpm = 192.0f;
constexpr std::size_t kMaxLiveBeats = 64;
constexpr std::size_t kMaxOfflineBeats = 65536;

// Musical tempo preference curve peaking smoothly around 124 BPM so 60-78 BPM
// half-tempo sub-harmonics never beat a genuine 120-156 BPM beat pulse.
float tempo_octave_prior(float bpm) noexcept {
  const float log_ratio = std::log2(bpm / 124.0f);
  return 0.62f + 0.38f * std::exp(-0.5f * (log_ratio / 0.42f) * (log_ratio / 0.42f));
}

} // namespace

struct MusicalIntelligenceEngine::Impl {
  std::uint32_t rate{};
  bool offline{};

  // Onset-flux STFT parameters (~11.6 ms hop at 44.1 kHz, ~10.7 ms at 48 kHz).
  std::size_t onset_win{1024};
  std::size_t onset_hop{512};
  kfr::dft_plan_real<float> onset_plan;
  kfr::univector<float> onset_hann;
  kfr::univector<float> onset_in;
  kfr::univector<kfr::complex<float>> onset_out;
  kfr::univector<kfr::u8> onset_scratch;
  std::vector<float> prev_log_mag;

  std::vector<float> onset_ring;
  std::size_t onset_used{};

  // Bounded onset strength envelope (~10 s window for live transition responsiveness).
  struct OnsetSample {
    std::uint64_t frame{};
    float strength{};
  };
  static constexpr std::size_t kLiveOnsetWindow = 768; // ~8.9 s @ 44.1 kHz
  std::deque<OnsetSample> onset_history;
  std::vector<OnsetSample> offline_onsets;
  std::size_t hops_since_tempo_eval{0};

  // Tempo & beat-phase tracking state.
  std::optional<float> raw_bpm;
  std::vector<Candidate> tempo_candidates;
  UncertaintyLevel tempo_uncertainty{UncertaintyLevel::unknown};
  float tempo_multiplier{1.0f};
  std::deque<float> recent_bpm_estimates;

  // Beat phase tracking.
  bool beat_locked{false};
  double beat_phase{0.0};
  double last_beat_frame{0.0};
  std::uint64_t beat_count{0};
  std::vector<Beat> beats;

  // Tonal engine (shared KFR HPCP + Key + Chord + Viterbi; omitted below 12 kHz).
  std::unique_ptr<TonalEngine> tonal;

  // Continuity & activity tracking.
  std::uint64_t epoch{0};
  std::uint64_t next_frame{0};
  std::uint64_t silent_frames{0};
  bool started{false};
  float signal_level{0.0f};
  TrackingState state{TrackingState::stopped};

  Impl(std::uint32_t sample_rate, bool offline_mode)
      : rate(sample_rate),
        offline(offline_mode),
        onset_win(sample_rate >= 64000 ? 2048 : (sample_rate < 12000 ? 256 : 1024)),
        onset_hop(sample_rate >= 64000 ? 1024 : (sample_rate < 12000 ? 128 : 512)),
        onset_plan(onset_win, kfr::dft_pack_format::CCs),
        onset_hann(onset_win),
        onset_in(onset_win),
        onset_out(onset_plan.complex_size()),
        onset_scratch(onset_plan.temp_size),
        prev_log_mag(onset_win / 2 + 1, 0.0f),
        onset_ring(onset_win, 0.0f),
        tonal(sample_rate >= 12000 ? std::make_unique<TonalEngine>(sample_rate, offline_mode) : nullptr) {
    for (std::size_t i = 0; i < onset_win; ++i) {
      onset_hann[i] = static_cast<float>(
          0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) /
                               static_cast<double>(onset_win - 1)));
    }
  }

  void clear_all() noexcept {
    onset_used = 0;
    std::fill(prev_log_mag.begin(), prev_log_mag.end(), 0.0f);
    onset_history.clear();
    offline_onsets.clear();
    hops_since_tempo_eval = 0;
    raw_bpm.reset();
    tempo_candidates.clear();
    tempo_uncertainty = UncertaintyLevel::unknown;
    recent_bpm_estimates.clear();
    beat_locked = false;
    beat_phase = 0.0;
    last_beat_frame = 0.0;
    beat_count = 0;
    beats.clear();
    silent_frames = 0;
    signal_level = 0.0f;
    state = TrackingState::stopped;
    if (tonal) tonal->reset();
  }

  // Evaluate tempo via normalized weighted autocorrelation + harmonic/sub-harmonic comb scoring.
  void evaluate_tempo_from_window(const std::deque<OnsetSample>& window_data,
                                  bool allow_smoothing) {
    const double hop_rate = static_cast<double>(rate) / static_cast<double>(onset_hop);
    const std::size_t n = window_data.size();
    const std::size_t min_frames_needed = static_cast<std::size_t>(std::ceil(1.6 * hop_rate));
    if (n < min_frames_needed) {
      tempo_uncertainty = UncertaintyLevel::unknown;
      return;
    }

    // Build zero-mean, half-wave local-adaptive onset curve with recency weighting.
    std::vector<float> env(n, 0.0f);
    double mean = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const float val = window_data[i].strength;
      env[i] = val;
      mean += val;
    }
    mean /= static_cast<double>(n);

    double energy = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      // Exponential recency weight favors the latest ~4 seconds on DJ transitions.
      const double age = static_cast<double>(n - 1 - i);
      const float recency = allow_smoothing ? static_cast<float>(std::exp(-age / (hop_rate * 4.5))) : 1.0f;
      const float centered = std::max(0.0f, env[i] - static_cast<float>(mean) * 0.65f);
      env[i] = centered * recency;
    }
    // Light 3-tap triangular smoothing keeps sharp single-hop impulses (click trains,
    // tight kicks) aligned across fractional-hop beat periods and improves parabolic
    // sub-hop tempo interpolation at high BPMs (e.g. 172 BPM).
    if (n >= 3) {
      std::vector<float> smooth(n, 0.0f);
      smooth[0] = 0.75f * env[0] + 0.25f * env[1];
      for (std::size_t i = 1; i + 1 < n; ++i) {
        smooth[i] = 0.25f * env[i - 1] + 0.5f * env[i] + 0.25f * env[i + 1];
      }
      smooth[n - 1] = 0.25f * env[n - 2] + 0.75f * env[n - 1];
      env = std::move(smooth);
    }
    for (float v : env) {
      energy += static_cast<double>(v) * static_cast<double>(v);
    }
    if (energy <= 1e-8) {
      raw_bpm.reset();
      tempo_uncertainty = UncertaintyLevel::unknown;
      return;
    }

    const std::size_t min_lag = std::max<std::size_t>(
        4, static_cast<std::size_t>(std::floor(60.0 * hop_rate / static_cast<double>(kMaxBpm))));
    const std::size_t max_lag = std::min<std::size_t>(
        n / 2, static_cast<std::size_t>(std::ceil(60.0 * hop_rate / static_cast<double>(kMinBpm))));
    if (min_lag >= max_lag) return;

    std::vector<float> acf(max_lag + 2, 0.0f);
    for (std::size_t lag = min_lag; lag <= max_lag; ++lag) {
      double dot = 0.0;
      double norm_a = 0.0;
      double norm_b = 0.0;
      const std::size_t count = n - lag;
      for (std::size_t i = 0; i < count; ++i) {
        const float a = env[i];
        const float b = env[i + lag];
        dot += static_cast<double>(a) * static_cast<double>(b);
        norm_a += static_cast<double>(a) * static_cast<double>(a);
        norm_b += static_cast<double>(b) * static_cast<double>(b);
      }
      const double denom = std::sqrt(norm_a * norm_b);
      acf[lag] = denom > 1e-12 ? static_cast<float>(dot / denom) : 0.0f;
    }

    // Score each candidate lag using multi-harmonic comb energy (1x, 2x, 3x beat period)
    // while checking sub-harmonic (lag/2) so double/half tempo octaves are resolved cleanly.
    struct TempoCandidate {
      float bpm{};
      float score{};
      float raw_acf{};
      std::size_t lag{};
    };
    std::vector<TempoCandidate> scored;
    scored.reserve(max_lag - min_lag + 1);

    for (std::size_t lag = min_lag; lag <= max_lag; ++lag) {
      float comb = acf[lag];
      float weight_sum = 1.0f;
      if (lag * 2 <= max_lag) {
        comb += 0.55f * acf[lag * 2];
        weight_sum += 0.55f;
      }
      if (lag * 3 <= max_lag) {
        comb += 0.25f * acf[lag * 3];
        weight_sum += 0.25f;
      }
      if (lag * 4 <= max_lag) {
        comb += 0.15f * acf[lag * 4];
        weight_sum += 0.15f;
      }
      float norm_comb = comb / weight_sum;

      // Refine lag with parabolic interpolation on acf around lag.
      double refined_lag = static_cast<double>(lag);
      if (lag > min_lag && lag < max_lag && acf[lag] >= acf[lag - 1] && acf[lag] >= acf[lag + 1]) {
        const double denom = static_cast<double>(acf[lag - 1]) - 2.0 * acf[lag] + acf[lag + 1];
        if (std::abs(denom) > 1e-9) {
          const double delta = std::clamp(0.5 * (acf[lag - 1] - acf[lag + 1]) / denom, -0.5, 0.5);
          refined_lag += delta;
        }
      }
      const float cand_bpm = static_cast<float>(60.0 * hop_rate / refined_lag);
      if (cand_bpm < kMinBpm || cand_bpm > kMaxBpm) continue;

      // Sub-harmonic disambiguation: if a shorter lag (double tempo) has strong
      // direct ACF energy, penalize half-tempo sub-harmonics caused by 2-beat snare patterns.
      float score = norm_comb * tempo_octave_prior(cand_bpm);
      const std::size_t half_lag = lag / 2;
      if (half_lag >= min_lag && cand_bpm < 94.0f && acf[half_lag] > acf[lag] * 0.45f && acf[half_lag] > 0.22f) {
        score *= 0.70f;
      }
      scored.push_back({cand_bpm, score, acf[lag], lag});
    }

    if (scored.empty()) return;

    std::sort(scored.begin(), scored.end(),
              [](const TempoCandidate& a, const TempoCandidate& b) { return a.score > b.score; });

    const auto& best = scored.front();
    // Compute mean score across lags to gauge periodicity contrast (reject white noise / flat audio).
    double avg_score = 0.0;
    for (const auto& c : scored) avg_score += c.score;
    avg_score /= static_cast<double>(scored.size());
    const float peak_to_mean = avg_score > 1e-6 ? static_cast<float>(best.score / avg_score) : 0.0f;

    if (best.raw_acf < 0.20f || peak_to_mean < 1.55f) {
      raw_bpm.reset();
      tempo_candidates.clear();
      tempo_uncertainty = UncertaintyLevel::unknown;
      return;
    }

    // Explicit octave-family resolution around best lag (half / 1x / double).
    float chosen_bpm = best.bpm;
    float chosen_score = best.score;
    const std::size_t half_lag = best.lag / 2;
    const std::size_t double_lag = best.lag * 2;
    if (half_lag >= min_lag && half_lag <= max_lag) {
      const float double_bpm = chosen_bpm * 2.0f;
      if (double_bpm <= 182.0f && chosen_bpm < 94.0f &&
          acf[half_lag] >= best.raw_acf * 0.42f && acf[half_lag] >= 0.24f) {
        chosen_bpm = double_bpm;
      }
    }
    if (double_lag <= max_lag && chosen_bpm > 158.0f) {
      const float half_bpm = chosen_bpm * 0.5f;
      // Only fold down from >158 BPM if the 2x period (half BPM) clearly dominates
      // (for example hip-hop offbeat hi-hats doubling an 88 BPM kick/snare groove).
      if (half_bpm >= 78.0f && acf[double_lag] >= best.raw_acf * 1.18f) {
        chosen_bpm = half_bpm;
      }
    }

    // Median smoothing over recent evaluations for rock-solid live display, while snapping
    // quickly if BPM jumps by > 5% (real DJ track transition or tempo ramp).
    if (allow_smoothing) {
      if (!recent_bpm_estimates.empty() &&
          std::abs(chosen_bpm - recent_bpm_estimates.back()) / std::max(1.0f, recent_bpm_estimates.back()) > 0.06f) {
        // Keep only the last 2 samples so a real transition settles rapidly.
        while (recent_bpm_estimates.size() > 1) recent_bpm_estimates.pop_front();
      }
      recent_bpm_estimates.push_back(chosen_bpm);
      if (recent_bpm_estimates.size() > 7) recent_bpm_estimates.pop_front();
      std::vector<float> tmp(recent_bpm_estimates.begin(), recent_bpm_estimates.end());
      std::sort(tmp.begin(), tmp.end());
      raw_bpm = tmp[tmp.size() / 2];
    } else {
      raw_bpm = chosen_bpm;
    }

    // Populate tempo candidates (primary + half/double alternatives).
    tempo_candidates.clear();
    const float display_bpm = *raw_bpm * tempo_multiplier;
    tempo_candidates.push_back({std::to_string(static_cast<int>(std::lround(display_bpm))) + " BPM",
                                std::clamp(chosen_score, 0.0f, 1.0f)});
    if (display_bpm * 0.5f >= 55.0f) {
      tempo_candidates.push_back({std::to_string(static_cast<int>(std::lround(display_bpm * 0.5f))) + " BPM",
                                  std::clamp(chosen_score * 0.6f, 0.0f, 1.0f)});
    }
    if (display_bpm * 2.0f <= 220.0f) {
      tempo_candidates.push_back({std::to_string(static_cast<int>(std::lround(display_bpm * 2.0f))) + " BPM",
                                  std::clamp(chosen_score * 0.6f, 0.0f, 1.0f)});
    }

    const double observed_seconds = static_cast<double>(n) / hop_rate;
    if (best.raw_acf >= 0.34f && peak_to_mean >= 1.85f && observed_seconds >= 2.8) {
      tempo_uncertainty = UncertaintyLevel::confident;
    } else {
      tempo_uncertainty = UncertaintyLevel::provisional;
    }

    // Align beat phase grid to the strongest periodic phase within the current window.
    align_beat_phase(window_data, *raw_bpm * tempo_multiplier);
  }

  void align_beat_phase(const std::deque<OnsetSample>& window_data, float bpm) {
    if (bpm < 30.0f || bpm > 300.0f || window_data.empty()) return;
    const double period_frames = static_cast<double>(rate) * 60.0 / static_cast<double>(bpm);
    if (period_frames <= 1.0) return;

    // Circular phase correlation of recent onsets against the candidate beat period.
    const std::size_t n = window_data.size();
    const std::size_t start_idx = n > 300 ? n - 300 : 0;
    double sum_cos = 0.0;
    double sum_sin = 0.0;
    double weight_total = 0.0;
    for (std::size_t i = start_idx; i < n; ++i) {
      const double w = static_cast<double>(window_data[i].strength);
      if (w <= 0.0) continue;
      const double angle = 2.0 * std::numbers::pi *
                           std::fmod(static_cast<double>(window_data[i].frame), period_frames) /
                           period_frames;
      sum_cos += w * std::cos(angle);
      sum_sin += w * std::sin(angle);
      weight_total += w;
    }
    if (weight_total <= 1e-9) return;

    double anchor_phase_rad = std::atan2(sum_sin, sum_cos);
    if (anchor_phase_rad < 0.0) anchor_phase_rad += 2.0 * std::numbers::pi;
    const double anchor_offset = (anchor_phase_rad / (2.0 * std::numbers::pi)) * period_frames;

    const double current_pos = static_cast<double>(window_data.back().frame);
    double rel = std::fmod(current_pos - anchor_offset, period_frames);
    if (rel < 0.0) rel += period_frames;
    const double target_phase = rel / period_frames;

    if (!beat_locked) {
      beat_phase = target_phase;
      last_beat_frame = current_pos - rel;
      beat_locked = true;
    } else {
      // Smooth circular phase pull (PLL) so beat phase never jumps discontinuously.
      double err = target_phase - beat_phase;
      if (err > 0.5) err -= 1.0;
      if (err < -0.5) err += 1.0;
      beat_phase = std::fmod(beat_phase + 0.25 * err + 1.0, 1.0);
    }
  }

  void process_onset_hop(std::uint64_t boundary) {
    double power = 0.0;
    for (std::size_t i = 0; i < onset_win; ++i) {
      const float s = onset_ring[i];
      power += static_cast<double>(s) * static_cast<double>(s);
      onset_in[i] = s * onset_hann[i];
    }
    const float rms = static_cast<float>(std::sqrt(power / static_cast<double>(onset_win)));
    // Smooth RMS activity meter in [0, 1] (dB-like perceptual compression).
    const float instant_level = rms > 1e-5f
        ? std::clamp(static_cast<float>((20.0 * std::log10(rms) + 54.0) / 54.0), 0.0f, 1.0f)
        : 0.0f;
    signal_level = 0.72f * signal_level + 0.28f * instant_level;

    float onset_val = 0.0f;
    if (rms < 1.5e-4f) {
      silent_frames = std::min<std::uint64_t>(static_cast<std::uint64_t>(rate) * 2, silent_frames + onset_hop);
      if (silent_frames >= rate) {
        state = TrackingState::silent;
        raw_bpm.reset();
        tempo_candidates.clear();
        tempo_uncertainty = UncertaintyLevel::unknown;
        recent_bpm_estimates.clear();
        onset_history.clear();
        beat_locked = false;
        beat_phase = 0.0;
        std::fill(prev_log_mag.begin(), prev_log_mag.end(), 0.0f);
        return;
      }
      // Brief quiet gaps between sparse beats (< 1s) must preserve the onset
      // timeline by recording a zero-flux hop rather than collapsing time.
      std::fill(prev_log_mag.begin(), prev_log_mag.end(), 0.0f);
    } else {
      silent_frames = 0;
      if (state == TrackingState::stopped || state == TrackingState::silent) {
        state = TrackingState::acquiring;
      }

      onset_plan.execute(onset_out, onset_in, onset_scratch.data());
      const std::size_t num_bins = onset_win / 2 + 1;
      const double bin_hz = static_cast<double>(rate) / static_cast<double>(onset_win);
      // Spectral flux focused on kick/snare/bass body ([40 Hz, 1800 Hz]) so offbeat hi-hats
      // do not double 80-95 BPM grooves while 120-175 BPM kicks stay razor sharp.
      const std::size_t max_onset_bin = std::min<std::size_t>(
          num_bins - 1, static_cast<std::size_t>(2200.0 / bin_hz));
      double flux = 0.0;
      for (std::size_t k = 1; k <= max_onset_bin; ++k) {
        const float mag = std::abs(onset_out[k]);
        const float lm = std::log1p(12.0f * mag);
        const float diff = lm - prev_log_mag[k];
        prev_log_mag[k] = lm;
        if (diff > 0.0f) {
          const double freq = static_cast<double>(k) * bin_hz;
          const float band_w = (freq < 220.0) ? 2.4f : (freq < 1000.0 ? 1.15f : 0.45f);
          flux += static_cast<double>(diff * band_w);
        }
      }
      onset_val = static_cast<float>(flux / static_cast<double>(std::max<std::size_t>(1, max_onset_bin)));
    }
    const std::uint64_t hop_center = boundary >= onset_hop ? boundary - onset_hop / 2 : 0;

    if (onset_history.size() >= kLiveOnsetWindow) onset_history.pop_front();
    onset_history.push_back({hop_center, onset_val});
    if (offline && offline_onsets.size() < 524288) {
      offline_onsets.push_back({hop_center, onset_val});
    }

    // Advance beat phase smoothly every hop when tempo is known.
    if (raw_bpm && *raw_bpm > 0.0f) {
      const float eff_bpm = *raw_bpm * tempo_multiplier;
      const double period_frames = static_cast<double>(rate) * 60.0 / static_cast<double>(eff_bpm);
      const double prev_phase = beat_phase;
      beat_phase += static_cast<double>(onset_hop) / period_frames;
      if (beat_phase >= 1.0) {
        const double overshoot_frames = (beat_phase - 1.0) * period_frames;
        beat_phase = std::fmod(beat_phase, 1.0);
        const std::uint64_t beat_frame = boundary > static_cast<std::uint64_t>(overshoot_frames)
            ? boundary - static_cast<std::uint64_t>(overshoot_frames)
            : (boundary > 0 ? boundary - 1 : 0);
        const std::uint64_t clamped_frame = beat_frame < boundary ? beat_frame : (boundary > 0 ? boundary - 1 : 0);
        if (beats.empty() || clamped_frame > beats.back().time.frame) {
          ++beat_count;
          const std::size_t limit = offline ? kMaxOfflineBeats : kMaxLiveBeats;
          if (beats.size() >= limit) {
            if (!offline) beats.erase(beats.begin());
          }
          if (beats.size() < limit) {
            beats.push_back({EventTime{epoch, clamped_frame}, std::clamp(onset_val * 2.0f, 0.1f, 1.0f)});
          }
        }
      } else if (!beat_locked && prev_phase == 0.0) {
        beat_locked = true;
      }
    }

    // Periodically re-evaluate tempo (~every 0.25 s in live mode, ~every 0.5 s in offline mode).
    ++hops_since_tempo_eval;
    const std::size_t eval_period = offline ? 44 : 22;
    if (hops_since_tempo_eval >= eval_period) {
      hops_since_tempo_eval = 0;
      evaluate_tempo_from_window(onset_history, !offline);
    }

    const auto tonal_snap = tonal ? tonal->snapshot() : TonalSnapshot{};
    const bool have_tempo = raw_bpm.has_value();
    const bool have_harmony = tonal_snap.rolling_key.key.has_value() || tonal_snap.current_chord.has_value();
    if (have_tempo || have_harmony) {
      state = TrackingState::tracking;
    }
  }
};

MusicalIntelligenceEngine::MusicalIntelligenceEngine(std::uint32_t sample_rate, bool offline_mode) {
  if (sample_rate < 8000 || sample_rate > 192000) {
    throw std::invalid_argument("MusicalIntelligenceEngine sample rate must be in [8000, 192000] Hz");
  }
  impl_ = std::make_unique<Impl>(sample_rate, offline_mode);
}

MusicalIntelligenceEngine::~MusicalIntelligenceEngine() = default;

void MusicalIntelligenceEngine::process(std::span<const float> mono_samples, std::uint64_t epoch,
                                        std::uint64_t first_frame, bool discontinuity) {
  auto& s = *impl_;
  if (epoch == 0) {
    s.clear_all();
    s.started = false;
    throw std::invalid_argument("MusicalIntelligenceEngine requires a nonzero epoch");
  }
  if (mono_samples.size() > std::numeric_limits<std::uint64_t>::max() - first_frame) {
    s.clear_all();
    s.started = false;
    throw std::overflow_error("MusicalIntelligenceEngine frame overflow");
  }
  if (!std::all_of(mono_samples.begin(), mono_samples.end(), [](float x) { return std::isfinite(x); })) {
    s.clear_all();
    s.started = false;
    throw std::invalid_argument("MusicalIntelligenceEngine received non-finite PCM");
  }

  const bool reset_needed = s.started && (discontinuity || s.epoch != epoch || s.next_frame != first_frame);
  if (reset_needed) {
    s.clear_all();
    s.state = TrackingState::reacquiring;
  }
  s.started = true;
  s.epoch = epoch;

  // Feed tonal engine when sample rate supports musical HPCP resolution (>= 12 kHz).
  if (s.tonal) {
    s.tonal->process(mono_samples, epoch, first_frame, reset_needed || discontinuity);
  }

  // Feed onset-flux & beat-phase engine.
  for (std::size_t i = 0; i < mono_samples.size(); ++i) {
    s.onset_ring[s.onset_used++] = mono_samples[i];
    if (s.onset_used == s.onset_win) {
      s.process_onset_hop(first_frame + i + 1);
      std::move(s.onset_ring.begin() + static_cast<std::ptrdiff_t>(s.onset_hop),
                s.onset_ring.end(), s.onset_ring.begin());
      s.onset_used = s.onset_win - s.onset_hop;
    }
  }
  s.next_frame = first_frame + mono_samples.size();
}

void MusicalIntelligenceEngine::reset() noexcept {
  impl_->clear_all();
  impl_->started = false;
}

void MusicalIntelligenceEngine::set_tempo_multiplier(float multiplier) noexcept {
  if (multiplier <= 0.65f) impl_->tempo_multiplier = 0.5f;
  else if (multiplier >= 1.5f) impl_->tempo_multiplier = 2.0f;
  else impl_->tempo_multiplier = 1.0f;
}

float MusicalIntelligenceEngine::tempo_multiplier() const noexcept {
  return impl_->tempo_multiplier;
}

TempoPhaseEstimate MusicalIntelligenceEngine::tempo_estimate() const {
  const auto& s = *impl_;
  TempoPhaseEstimate out;
  if (s.raw_bpm) {
    out.bpm = *s.raw_bpm * s.tempo_multiplier;
  }
  out.candidates = s.tempo_candidates;
  out.beat_phase = static_cast<float>(std::clamp(s.beat_phase, 0.0, 0.9999));
  out.uncertainty = s.tempo_uncertainty;
  out.beat_count = s.beat_count;
  out.beats = s.beats;
  return out;
}

TonalSnapshot MusicalIntelligenceEngine::tonal_snapshot() const {
  return impl_->tonal ? impl_->tonal->snapshot() : TonalSnapshot{};
}

float MusicalIntelligenceEngine::signal_level() const noexcept {
  return impl_->signal_level;
}

TrackingState MusicalIntelligenceEngine::tracking_state() const noexcept {
  return impl_->state;
}

Snapshot MusicalIntelligenceEngine::snapshot(std::int64_t publication_monotonic_ns,
                                             const std::string& configuration_id) const {
  const auto& s = *impl_;
  const auto tonal = s.tonal ? s.tonal->snapshot() : TonalSnapshot{};
  Snapshot out;
  out.state = s.state;
  out.observed_through = EventTime{s.epoch, s.next_frame};
  out.publication_monotonic_ns = publication_monotonic_ns;
  out.analysis_delay_frames = s.tonal ? s.tonal->hop_size() : s.onset_hop;
  out.sample_rate = s.rate;
  out.estimator_version = "beatglass-musical-intelligence-v2";
  out.configuration_id = configuration_id;
  out.signal_level = s.signal_level;

  if (s.state != TrackingState::tracking) {
    out.harmony_uncertainty = uncertainty_label(UncertaintyLevel::unknown);
    out.tempo_uncertainty = uncertainty_label(UncertaintyLevel::unknown);
    return out;
  }

  if (s.raw_bpm && std::isfinite(*s.raw_bpm) && *s.raw_bpm > 0.0f) {
    out.bpm = *s.raw_bpm * s.tempo_multiplier;
    out.beat_phase = static_cast<float>(std::clamp(s.beat_phase, 0.0, 0.9999));
  }
  out.tempo_candidates = s.tempo_candidates;
  out.tempo_uncertainty = uncertainty_label(s.tempo_uncertainty);
  out.beats = s.beats;

  const auto& key_est = s.offline ? tonal.track_key : tonal.rolling_key;
  if (key_est.key) {
    out.key_candidates.push_back({key_est.key->label, key_est.strength});
    out.camelot_key = key_est.key->camelot;
    if (key_est.alternative) {
      out.key_candidates.push_back({key_est.alternative->label,
                                    std::max(0.0f, key_est.strength - key_est.margin)});
      out.alternative_key = key_est.alternative->label;
      out.alternative_camelot = key_est.alternative->camelot;
    }
  }
  out.harmony_uncertainty = uncertainty_label(key_est.uncertainty);

  // Clamp chord segment ends to observed_through to maintain Snapshot invariant.
  out.chords.reserve(tonal.recent_chords.size());
  for (auto seg : tonal.recent_chords) {
    if (seg.start.epoch != s.epoch) continue;
    if (seg.end.frame > s.next_frame) seg.end.frame = s.next_frame;
    if (seg.end.frame > seg.start.frame) {
      out.chords.push_back(std::move(seg));
    }
  }
  return out;
}

TrackAnalysisResult MusicalIntelligenceEngine::finalize_track(
    const std::string& format, std::uint32_t channels, std::uint64_t total_frames,
    std::vector<WaveformBucket> waveform, std::vector<float> spectrum) const {
  auto& s = *impl_;
  TrackAnalysisResult res;
  res.format = format;
  res.sample_rate = s.rate;
  res.channels = channels;
  res.total_frames = total_frames;
  res.duration_seconds = s.rate > 0 ? static_cast<double>(total_frames) / static_cast<double>(s.rate) : 0.0;

  // Compute global track-level tempo over the full onset curve for maximum accuracy.
  if (s.offline && !s.offline_onsets.empty()) {
    // Evaluate global tempo on up to the first 60 seconds (or full track) in a deque copy.
    const std::size_t limit = std::min<std::size_t>(s.offline_onsets.size(), 5500);
    std::deque<Impl::OnsetSample> global_window(s.offline_onsets.begin(),
                                                s.offline_onsets.begin() + static_cast<std::ptrdiff_t>(limit));
    s.evaluate_tempo_from_window(global_window, false);
  } else if (!s.onset_history.empty()) {
    s.evaluate_tempo_from_window(s.onset_history, false);
  }

  if (s.raw_bpm && std::isfinite(*s.raw_bpm) && *s.raw_bpm > 0.0f) {
    res.bpm = *s.raw_bpm * s.tempo_multiplier;
    res.tempo_uncertainty = s.tempo_uncertainty;
  }

  if (s.tonal) {
    res.track_key = s.tonal->finalize_track_key();
    res.tuning_offset_semitones = s.tonal->snapshot().tuning_offset_semitones;
  } else {
    res.track_key.uncertainty = UncertaintyLevel::unknown;
    res.tuning_offset_semitones = 0.0f;
  }

  // Build consistent beat grid across the track when BPM is known.
  if (res.bpm && *res.bpm > 0.0f && total_frames > 0 && s.rate > 0) {
    const double period = static_cast<double>(s.rate) * 60.0 / static_cast<double>(*res.bpm);
    if (period >= 1.0) {
      // Find optimal phase offset over full offline onset sequence.
      double sum_cos = 0.0;
      double sum_sin = 0.0;
      const auto& source_onsets = s.offline ? s.offline_onsets : std::vector<Impl::OnsetSample>(s.onset_history.begin(), s.onset_history.end());
      for (const auto& o : source_onsets) {
        const double angle = 2.0 * std::numbers::pi * std::fmod(static_cast<double>(o.frame), period) / period;
        sum_cos += static_cast<double>(o.strength) * std::cos(angle);
        sum_sin += static_cast<double>(o.strength) * std::sin(angle);
      }
      double phase_rad = std::atan2(sum_sin, sum_cos);
      if (phase_rad < 0.0) phase_rad += 2.0 * std::numbers::pi;
      double pos = (phase_rad / (2.0 * std::numbers::pi)) * period;
      while (pos < static_cast<double>(total_frames) && res.beat_frames.size() < kMaxOfflineBeats) {
        res.beat_frames.push_back(static_cast<std::uint64_t>(std::llround(pos)));
        pos += period;
      }
    }
  } else {
    res.beat_frames.reserve(s.beats.size());
    for (const auto& b : s.beats) res.beat_frames.push_back(b.time.frame);
  }

  if (s.tonal) {
    res.chords = s.offline ? s.tonal->finalize_track_chords() : s.tonal->snapshot().recent_chords;
  }
  res.waveform = std::move(waveform);
  res.spectrum = std::move(spectrum);
  return res;
}

// --- LiveMusicalPipeline ---

void LiveMusicalPipeline::on_vis_invalidate(void* ctx) noexcept {
  if (auto* self = static_cast<LiveMusicalPipeline*>(ctx)) {
    self->pending_vis_.reset();
    self->vis_cleared_ = true;
  }
}

LiveMusicalPipeline::LiveMusicalPipeline(std::string configuration_id)
    : configuration_id_(std::move(configuration_id)),
      visualizer_(std::make_unique<VisualizationProcessor>(&LiveMusicalPipeline::on_vis_invalidate, this)) {}

LiveMusicalPipeline::~LiveMusicalPipeline() = default;

bool LiveMusicalPipeline::next_revision() noexcept {
  if (revision_ == std::numeric_limits<std::uint64_t>::max()) {
    exhausted_ = true;
    pending_.reset();
    return false;
  }
  ++revision_;
  return true;
}

bool LiveMusicalPipeline::queue_clear() noexcept {
  if (!next_revision()) return false;
  pending_ = PresentationUpdate{revision_, {}};
  return true;
}

bool LiveMusicalPipeline::queue_snapshot(std::uint64_t publication_ns) {
  if (!engine_) return true;
  if (!next_revision()) return false;
  auto snap = engine_->snapshot(static_cast<std::int64_t>(publication_ns), configuration_id_);
  pending_ = PresentationUpdate{revision_, std::make_shared<const Snapshot>(std::move(snap))};
  published_active_ = true;
  last_publish_ns_ = publication_ns;
  last_published_bpm_ = bpm_;
  const auto ts = engine_->tonal_snapshot();
  last_published_key_ = ts.rolling_key.key ? ts.rolling_key.key->label : std::string{};
  last_published_chord_ = ts.current_chord ? ts.current_chord->symbol : std::string{};
  return true;
}

bool LiveMusicalPipeline::clear() noexcept {
  engine_.reset();
  if (visualizer_) visualizer_->reset();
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
  if (published_active_) {
    published_active_ = false;
    last_published_bpm_.reset();
    last_published_key_.clear();
    last_published_chord_.clear();
    return queue_clear();
  }
  return true;
}

bool LiveMusicalPipeline::publish_clear() noexcept {
  engine_.reset();
  if (visualizer_) visualizer_->reset();
  bpm_.reset();
  observed_.reset();
  published_active_ = false;
  last_published_bpm_.reset();
  last_published_key_.clear();
  last_published_chord_.clear();
  rate_ = 0;
  channels_ = 0;
  silent_frames_ = 0;
  have_audio_time_ = false;
  last_audio_ns_ = 0;
  return queue_clear();
}

void LiveMusicalPipeline::set_tempo_multiplier(float multiplier) noexcept {
  if (multiplier <= 0.65f) tempo_multiplier_ = 0.5f;
  else if (multiplier >= 1.5f) tempo_multiplier_ = 2.0f;
  else tempo_multiplier_ = 1.0f;
  if (engine_) {
    engine_->set_tempo_multiplier(tempo_multiplier_);
    last_publish_ns_ = 0; // Force immediate republish on next ingest/tick.
  }
}

float LiveMusicalPipeline::tempo_multiplier() const noexcept {
  return tempo_multiplier_;
}

bool LiveMusicalPipeline::ingest(const LiveCaptureChunk& chunk, std::uint64_t now_ns) noexcept {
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
    if ((chunk.host_time_ns - now_ns) > kMaxFutureSkewNs) return clear();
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
  if (!reduce_loudest_channel(chunk.samples, chunk.channels, mono_)) {
    publish_clear();
    return false;
  }

  bool signal = false;
  for (const float sample : mono_) {
    if (std::abs(sample) > 0.00015f) {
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
    if (engine_ || bpm_ || observed_ || published_active_) {
      engine_.reset();
      if (visualizer_) visualizer_->reset();
      bpm_.reset();
      observed_.reset();
      if (invalidation_generation_ == std::numeric_limits<std::uint64_t>::max()) {
        exhausted_ = true;
        return false;
      }
      ++invalidation_generation_;
      if (published_active_) {
        published_active_ = false;
        return queue_clear();
      }
    }
    return true;
  }

  last_audio_ns_ = now_ns;
  have_audio_time_ = true;

  try {
    if (!engine_) {
      engine_ = std::make_unique<MusicalIntelligenceEngine>(rate_, false);
      engine_->set_tempo_multiplier(tempo_multiplier_);
    }
    engine_->process(mono_, chunk.epoch, chunk.first_frame, chunk.discontinuity);

    // Clamp mono into [-1, 1] for VisualizationProcessor's strict range check.
    std::vector<float> vis_pcm(mono_.size());
    for (std::size_t i = 0; i < mono_.size(); ++i) {
      vis_pcm[i] = std::clamp(mono_[i], -1.0f, 1.0f);
    }
    if (visualizer_) {
      try {
        if (auto vf = visualizer_->process(chunk.epoch, chunk.first_frame, rate_, vis_pcm, chunk.discontinuity)) {
          pending_vis_ = std::move(*vf);
          vis_cleared_ = false;
        }
      } catch (...) {
        visualizer_->reset();
      }
    }

    const auto te = engine_->tempo_estimate();
    const auto ts = engine_->tonal_snapshot();
    bpm_ = te.bpm;
    observed_ = EventTime{chunk.epoch, chunk.first_frame + frames};

    const bool has_any_estimate = bpm_.has_value() || ts.rolling_key.key.has_value() || ts.current_chord.has_value();
    if (has_any_estimate) {
      const std::string cur_key = ts.rolling_key.key ? ts.rolling_key.key->label : std::string{};
      const std::string cur_chord = ts.current_chord ? ts.current_chord->symbol : std::string{};
      const bool bpm_changed = (bpm_.has_value() != last_published_bpm_.has_value()) ||
                               (bpm_ && last_published_bpm_ && std::abs(*bpm_ - *last_published_bpm_) >= 0.15f);
      const bool musical_changed = bpm_changed || (cur_key != last_published_key_) || (cur_chord != last_published_chord_);
      const bool due = !published_active_ || musical_changed || last_publish_ns_ == 0 ||
                       (now_ns >= last_publish_ns_ && (now_ns - last_publish_ns_) >= kPublishIntervalNs);
      if (due) {
        return queue_snapshot(now_ns);
      }
    } else if (published_active_) {
      if (invalidation_generation_ == std::numeric_limits<std::uint64_t>::max()) {
        exhausted_ = true;
        return false;
      }
      ++invalidation_generation_;
      published_active_ = false;
      return queue_clear();
    }
  } catch (...) {
    publish_clear();
    return false;
  }
  return true;
}

bool LiveMusicalPipeline::check_staleness(std::uint64_t now_ns) noexcept {
  if (have_audio_time_ && now_ns >= last_audio_ns_ && (now_ns - last_audio_ns_) > kMaxSilenceNs) {
    return clear();
  }
  return !exhausted_;
}

std::optional<PresentationUpdate> LiveMusicalPipeline::take_update() noexcept {
  auto out = std::move(pending_);
  pending_.reset();
  return out;
}

std::optional<VisualizationFrame> LiveMusicalPipeline::take_visualization() noexcept {
  auto out = std::move(pending_vis_);
  pending_vis_.reset();
  return out;
}

bool LiveMusicalPipeline::consume_visualization_cleared() noexcept {
  const bool was = vis_cleared_;
  vis_cleared_ = false;
  return was;
}

std::optional<float> LiveMusicalPipeline::bpm() const noexcept { return bpm_; }
std::optional<EventTime> LiveMusicalPipeline::observed_through() const noexcept { return observed_; }
std::uint64_t LiveMusicalPipeline::invalidation_generation() const noexcept { return invalidation_generation_; }
bool LiveMusicalPipeline::exhausted() const noexcept { return exhausted_; }

std::uint64_t LiveMusicalPipeline::now_ns() noexcept {
  const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count();
  return ns > 0 ? static_cast<std::uint64_t>(ns) : 0;
}

} // namespace beatglass
