#include "beatglass/core/harmony.hpp"
#include "beatglass/core/musical_intelligence.hpp"
#include "beatglass/core/tonal_engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr std::uint32_t kRate = 44100;

double midi_to_hz(double midi, double a4_hz = 440.0) {
  return a4_hz * std::pow(2.0, (midi - 69.0) / 12.0);
}

struct ChordSpec {
  std::uint8_t root{};
  beatglass::MusicalMode quality{beatglass::MusicalMode::major};
  double beats{4.0};
};

struct AnnotatedTrack {
  std::string name;
  std::string genre;
  double bpm{};
  std::uint8_t key_pc{};
  beatglass::MusicalMode key_mode{beatglass::MusicalMode::minor};
  double a4_hz{440.0};
  std::vector<ChordSpec> progression;
  int repeats{2};
  bool drums{true};
  bool harmony{true};
};

struct GroundTruthChord {
  std::uint64_t start_frame{};
  std::uint64_t end_frame{};
  std::string label;
};

struct SynthesizedTrack {
  std::vector<float> mono;
  std::vector<GroundTruthChord> chords;
  std::vector<std::uint64_t> beats;
};

SynthesizedTrack render_track(const AnnotatedTrack& spec, std::uint32_t seed = 1337) {
  SynthesizedTrack out;
  const double beat_sec = spec.bpm > 0.0 ? 60.0 / spec.bpm : 0.5;
  double total_sec = 0.0;
  for (int r = 0; r < spec.repeats; ++r) {
    for (const auto& c : spec.progression) total_sec += c.beats * beat_sec;
  }
  const std::size_t total_frames = static_cast<std::size_t>(std::llround(total_sec * kRate));
  out.mono.assign(total_frames, 0.0f);

  // Ground truth beats.
  if (spec.bpm > 0.0) {
    for (double t = 0.0; t < total_sec; t += beat_sec) {
      out.beats.push_back(static_cast<std::uint64_t>(std::llround(t * kRate)));
    }
  }

  std::mt19937 rng(seed);
  std::uniform_real_distribution<float> noise_dist(-1.0f, 1.0f);

  std::size_t cursor = 0;
  for (int r = 0; r < spec.repeats; ++r) {
    for (const auto& c : spec.progression) {
      const double dur = c.beats * beat_sec;
      const std::size_t seg_frames = static_cast<std::size_t>(std::llround(dur * kRate));
      const std::size_t seg_end = std::min(total_frames, cursor + seg_frames);
      const std::string sym = beatglass::chord_symbol(c.root, c.quality);
      if (seg_end > cursor && spec.harmony) {
        out.chords.push_back({cursor, seg_end, sym});
      }

      const int third = (c.quality == beatglass::MusicalMode::minor) ? 3 : 4;
      const double bass_f = midi_to_hz(36 + c.root, spec.a4_hz);
      const double root_f = midi_to_hz(60 + c.root, spec.a4_hz);
      const double third_f = midi_to_hz(60 + c.root + third, spec.a4_hz);
      const double fifth_f = midi_to_hz(60 + c.root + 7, spec.a4_hz);
      const double oct_f = midi_to_hz(72 + c.root, spec.a4_hz);

      for (std::size_t i = cursor; i < seg_end; ++i) {
        const double t = static_cast<double>(i) / kRate;
        const double seg_t = static_cast<double>(i - cursor) / kRate;
        const double env = std::min(1.0, seg_t / 0.015) * std::min(1.0, (dur - seg_t) / 0.025 + 0.01);
        double s = 0.0;

        if (spec.harmony) {
          // Pumping sidechained bassline
          const double beat_pos = std::fmod(t, beat_sec);
          const double pump = spec.drums ? (0.45 + 0.55 * std::min(1.0, beat_pos / (beat_sec * 0.35))) : 1.0;
          s += pump * (0.26 * std::sin(2.0 * std::numbers::pi * bass_f * t) +
                       0.11 * std::sin(2.0 * std::numbers::pi * 2.0 * bass_f * t));
          auto voice = [&](double f, double amp) {
            return amp * (0.62 * std::sin(2.0 * std::numbers::pi * f * t) +
                          0.26 * std::sin(2.0 * std::numbers::pi * 2.0 * f * t) +
                          0.12 * std::sin(2.0 * std::numbers::pi * 3.0 * f * t));
          };
          s += voice(root_f, 0.20) + voice(third_f, 0.18) + voice(fifth_f, 0.18) + voice(oct_f, 0.08);
          s *= std::clamp(env, 0.0, 1.0);
        }

        if (spec.drums && spec.bpm > 0.0) {
          const double beat_pos = std::fmod(t, beat_sec);
          const int beat_num = static_cast<int>(std::floor(t / beat_sec));
          // Kick on every beat (house/techno) or beats 1 & 3 (hip-hop/DnB style variation)
          const bool kick_here = (spec.genre != "Hip-Hop") || (beat_num % 2 == 0);
          if (kick_here && beat_pos < 0.095) {
            const double k_env = std::exp(-beat_pos * 40.0);
            const double k_phase = 2.0 * std::numbers::pi *
                (48.0 * beat_pos + 95.0 * (1.0 - std::exp(-beat_pos * 36.0)) / 36.0);
            s += 0.44 * k_env * std::sin(k_phase);
          }
          // Snare on 2 and 4
          if ((beat_num % 2 == 1) && beat_pos < 0.055) {
            const double sn_env = std::exp(-beat_pos * 60.0);
            s += sn_env * (0.16 * std::sin(2.0 * std::numbers::pi * 210.0 * beat_pos) + 0.08 * noise_dist(rng));
          }
          // Offbeat hi-hat
          const double half_beat = std::fmod(t + beat_sec * 0.5, beat_sec);
          if (half_beat < 0.022) {
            s += 0.05 * std::exp(-half_beat * 140.0) * noise_dist(rng);
          }
        }
        out.mono[i] = static_cast<float>(std::clamp(s, -0.98, 0.98));
      }
      cursor = seg_end;
    }
  }
  return out;
}

double median(std::vector<double> v) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t m = v.size() / 2;
  return (v.size() % 2 == 0) ? 0.5 * (v[m - 1] + v[m]) : v[m];
}

double percentile(std::vector<double> v, double p) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t idx = std::min(v.size() - 1, static_cast<std::size_t>(std::floor(p * static_cast<double>(v.size() - 1))));
  return v[idx];
}

std::string chord_at_frame(const std::vector<beatglass::ChordSegment>& segs, std::uint64_t frame) {
  for (const auto& s : segs) {
    if (frame >= s.start.frame && frame < s.end.frame) return s.chord.label;
  }
  return "";
}

} // namespace

int main() {
  using beatglass::MusicalMode;
  const std::vector<AnnotatedTrack> corpus = {
      {"Night Drive", "House", 124.0, 9, MusicalMode::minor, 440.0,
       {{9, MusicalMode::minor, 4}, {5, MusicalMode::major, 4}, {0, MusicalMode::major, 4}, {7, MusicalMode::major, 4}}, 2},
      {"Glasshouse", "Deep House", 118.0, 4, MusicalMode::minor, 440.0,
       {{4, MusicalMode::minor, 4}, {0, MusicalMode::major, 4}, {7, MusicalMode::major, 4}, {2, MusicalMode::major, 4}}, 2},
      {"Velvet Dawn", "Melodic Techno", 128.0, 2, MusicalMode::minor, 442.0,
       {{2, MusicalMode::minor, 4}, {10, MusicalMode::major, 4}, {5, MusicalMode::major, 4}, {0, MusicalMode::major, 4}}, 2},
      {"Solar Flare", "EDM", 128.0, 0, MusicalMode::major, 440.0,
       {{0, MusicalMode::major, 4}, {7, MusicalMode::major, 4}, {9, MusicalMode::minor, 4}, {5, MusicalMode::major, 4}}, 2},
      {"Pulse Drift", "Techno", 140.0, 6, MusicalMode::minor, 438.0,
       {{6, MusicalMode::minor, 4}, {2, MusicalMode::major, 4}, {9, MusicalMode::major, 4}, {4, MusicalMode::major, 4}}, 2},
      {"Boom Bap City", "Hip-Hop", 88.0, 0, MusicalMode::minor, 440.0,
       {{0, MusicalMode::minor, 4}, {8, MusicalMode::major, 4}, {3, MusicalMode::major, 4}, {10, MusicalMode::major, 4}}, 2},
      {"Liquid Rush", "DnB", 174.0, 5, MusicalMode::minor, 440.0,
       {{5, MusicalMode::minor, 4}, {1, MusicalMode::major, 4}, {8, MusicalMode::major, 4}, {3, MusicalMode::major, 4}}, 3},
      {"Golden Hour", "Pop", 110.0, 7, MusicalMode::major, 440.0,
       {{7, MusicalMode::major, 4}, {2, MusicalMode::major, 4}, {4, MusicalMode::minor, 4}, {0, MusicalMode::major, 4}}, 2},
      {"Submerged", "Garage", 132.0, 7, MusicalMode::minor, 444.0,
       {{7, MusicalMode::minor, 4}, {3, MusicalMode::major, 4}, {10, MusicalMode::major, 4}, {5, MusicalMode::major, 4}}, 2},
      {"Prism Walk", "Synthwave", 104.0, 5, MusicalMode::major, 440.0,
       {{5, MusicalMode::major, 4}, {0, MusicalMode::major, 4}, {2, MusicalMode::minor, 4}, {10, MusicalMode::major, 4}}, 2},
      {"Neon Circuit", "Trance", 138.0, 11, MusicalMode::minor, 440.0,
       {{11, MusicalMode::minor, 4}, {7, MusicalMode::major, 4}, {2, MusicalMode::major, 4}, {9, MusicalMode::major, 4}}, 2},
      {"Coastline", "Indie Dance", 122.0, 3, MusicalMode::major, 440.0,
       {{3, MusicalMode::major, 4}, {10, MusicalMode::major, 4}, {0, MusicalMode::minor, 4}, {8, MusicalMode::major, 4}}, 2},
  };

  int key_exact = 0;
  int key_camelot_compat = 0;
  int tempo_ok = 0;
  int octave_errors = 0;
  double chord_acc_sum = 0.0;
  double phase_mae_sum = 0.0;
  std::vector<double> bpm_settle_times;
  std::vector<double> key_settle_times;
  std::vector<double> chord_delays_ms;

  std::cout << "# Beatglass Musical Intelligence Benchmark Report\n\n";
  std::cout << "> Note: Automated CTest runs evaluate deterministic synthesized music fixtures\n"
            << "> (multi-instrument kick, snare, bass, pad, and arp progressions) so CI stays\n"
            << "> self-contained without copyrighted audio. Use `beatglass-cli --json <path>`\n"
            << "> to evaluate real annotated audio files or mixes.\n\n";
  std::cout << "## 1. Synthetic Annotated Music Corpus (12 Tracks)\n\n";
  std::cout << "| Track | Genre | True BPM | Est BPM | True Key | Est Key (Camelot) | Uncertainty | Chord Acc | Beat Phase MAE | Live Chord Delay (med) |\n";
  std::cout << "| --- | --- | ---: | ---: | --- | --- | --- | ---: | ---: | ---: |\n";

  for (std::size_t idx = 0; idx < corpus.size(); ++idx) {
    const auto& spec = corpus[idx];
    const auto synth = render_track(spec, static_cast<std::uint32_t>(100 + idx));
    const auto true_key = beatglass::make_musical_key(spec.key_pc, spec.key_mode);

    // Offline track analysis
    beatglass::MusicalIntelligenceEngine offline(kRate, true);
    offline.process(synth.mono, 1, 0, false);
    const auto res = offline.finalize_track("WAV", 1, synth.mono.size());

    const double est_bpm = res.bpm.value_or(0.0);
    const bool bpm_match = res.bpm && std::abs(est_bpm - spec.bpm) / spec.bpm <= 0.025;
    const bool half_or_double = res.bpm && !bpm_match &&
        (std::abs(est_bpm * 2.0 - spec.bpm) / spec.bpm <= 0.04 ||
         std::abs(est_bpm * 0.5 - spec.bpm) / spec.bpm <= 0.04);
    if (bpm_match) ++tempo_ok;
    if (half_or_double) ++octave_errors;

    const bool exact_key = res.track_key.key &&
        res.track_key.key->pitch_class == true_key.pitch_class &&
        res.track_key.key->mode == true_key.mode;
    const bool compat_key = res.track_key.key &&
        beatglass::keys_harmonically_compatible(*res.track_key.key, true_key);
    if (exact_key) ++key_exact;
    if (compat_key) ++key_camelot_compat;

    // Frame-level chord accuracy (sampled every 100 ms)
    int chord_total = 0;
    int chord_hits = 0;
    for (const auto& gt : synth.chords) {
      for (std::uint64_t f = gt.start_frame + kRate / 10; f + kRate / 10 < gt.end_frame; f += kRate / 10) {
        ++chord_total;
        if (chord_at_frame(res.chords, f) == gt.label) ++chord_hits;
      }
    }
    const double chord_acc = chord_total > 0 ? 100.0 * static_cast<double>(chord_hits) / chord_total : 0.0;
    chord_acc_sum += chord_acc;

    // Beat phase MAE against ground-truth beat grid (in beats, 0..0.5)
    const double period = kRate * 60.0 / spec.bpm;
    double phase_err_sum = 0.0;
    int phase_n = 0;
    for (std::uint64_t bf : res.beat_frames) {
      double rel = std::fmod(static_cast<double>(bf), period) / period;
      double err = std::min(rel, 1.0 - rel);
      phase_err_sum += err;
      ++phase_n;
    }
    const double phase_mae_beats = phase_n > 0 ? phase_err_sum / phase_n : 0.5;
    phase_mae_sum += phase_mae_beats;

    // Live causal simulation: settling time & chord-change delay
    beatglass::MusicalIntelligenceEngine live(kRate, false);
    constexpr std::size_t kChunk = 1024;
    double bpm_settled = -1.0;
    double key_settled = -1.0;
    std::vector<double> track_chord_delays;
    std::vector<bool> gt_detected(synth.chords.size(), false);

    for (std::size_t pos = 0; pos < synth.mono.size(); pos += kChunk) {
      const std::size_t n = std::min(kChunk, synth.mono.size() - pos);
      live.process(std::span<const float>(synth.mono.data() + pos, n), 1, pos, false);
      const double now_sec = static_cast<double>(pos + n) / kRate;
      const auto te = live.tempo_estimate();
      const auto ts = live.tonal_snapshot();
      if (bpm_settled < 0.0 && te.bpm && std::abs(*te.bpm - spec.bpm) / spec.bpm <= 0.025) {
        bpm_settled = now_sec;
      }
      if (key_settled < 0.0 && ts.rolling_key.key &&
          beatglass::keys_harmonically_compatible(*ts.rolling_key.key, true_key)) {
        key_settled = now_sec;
      }
      if (ts.current_chord) {
        for (std::size_t ci = 1; ci < synth.chords.size(); ++ci) {
          if (gt_detected[ci]) continue;
          const auto& gt = synth.chords[ci];
          if (pos + n >= gt.start_frame && pos + n < gt.end_frame &&
              ts.current_chord->symbol == gt.label) {
            const double delay_ms = 1000.0 * static_cast<double>((pos + n) - gt.start_frame) / kRate;
            track_chord_delays.push_back(delay_ms);
            chord_delays_ms.push_back(delay_ms);
            gt_detected[ci] = true;
          }
        }
      }
    }
    if (bpm_settled >= 0.0) bpm_settle_times.push_back(bpm_settled);
    if (key_settled >= 0.0) key_settle_times.push_back(key_settled);

    const std::string est_key_str = res.track_key.key
        ? (res.track_key.key->label + " (" + res.track_key.key->camelot + ")")
        : "Unknown";
    std::cout << "| " << spec.name << " | " << spec.genre << " | "
              << std::fixed << std::setprecision(1) << spec.bpm << " | "
              << est_bpm << " | "
              << true_key.label << " (" << true_key.camelot << ") | "
              << est_key_str << " | "
              << beatglass::uncertainty_label(res.track_key.uncertainty) << " | "
              << std::setprecision(1) << chord_acc << "% | "
              << std::setprecision(3) << phase_mae_beats << " beats | "
              << std::setprecision(0) << median(track_chord_delays) << " ms |\n";
  }

  std::cout << "\n### Corpus Summary\n\n";
  std::cout << std::fixed << std::setprecision(1)
            << "- **Tempo accuracy (±2.5%)**: " << tempo_ok << "/" << corpus.size()
            << " (" << (100.0 * tempo_ok / corpus.size()) << "%)\n"
            << "- **Half/double-tempo error rate**: " << octave_errors << "/" << corpus.size()
            << " (" << (100.0 * octave_errors / corpus.size()) << "%)\n"
            << "- **Exact key accuracy**: " << key_exact << "/" << corpus.size()
            << " (" << (100.0 * key_exact / corpus.size()) << "%)\n"
            << "- **Camelot-compatible key accuracy (exact / relative / ±1)**: " << key_camelot_compat << "/" << corpus.size()
            << " (" << (100.0 * key_camelot_compat / corpus.size()) << "%)\n"
            << "- **Mean chord accuracy**: " << (chord_acc_sum / corpus.size()) << "%\n"
            << "- **Mean beat-phase MAE**: " << std::setprecision(3) << (phase_mae_sum / corpus.size()) << " beats\n"
            << "- **Live BPM settling time (median)**: " << std::setprecision(2) << median(bpm_settle_times) << " s\n"
            << "- **Live Key settling time (median)**: " << std::setprecision(2) << median(key_settle_times) << " s\n"
            << "- **Live chord-change delay (median / p95)**: " << std::setprecision(0)
            << median(chord_delays_ms) << " ms / " << percentile(chord_delays_ms, 0.95) << " ms\n\n";

  // Section 2: DJ Transitions Benchmark (sustained settling & hard assertions)
  std::cout << "## 2. Simulated DJ Transitions (Live Causal Pipeline)\n\n";
  std::cout << "| Scenario | Target BPM | Settled BPM | BPM Settle (sustained) | Target Key | Settled Key | Exact Key | Key Settle | Mid-Mix Uncertainty |\n";
  std::cout << "| --- | ---: | ---: | ---: | --- | --- | :---: | ---: | --- |\n";

  int transitions_bpm_ok = 0;
  int transitions_key_exact = 0;
  int transitions_key_compat = 0;
  bool clashing_fade_uncertain = false;

  auto run_transition = [&](const std::string& label, const AnnotatedTrack& a, const AnnotatedTrack& b,
                            double crossfade_sec, double silence_gap_sec, bool is_clashing_fade = false) {
    const auto sa = render_track(a, 501);
    const auto sb = render_track(b, 502);
    const std::size_t cf_frames = static_cast<std::size_t>(std::llround(crossfade_sec * kRate));
    const std::size_t gap_frames = static_cast<std::size_t>(std::llround(silence_gap_sec * kRate));

    std::vector<float> mix;
    std::size_t transition_point = 0;
    if (gap_frames > 0) {
      mix.insert(mix.end(), sa.mono.begin(), sa.mono.end());
      mix.insert(mix.end(), gap_frames, 0.0f);
      transition_point = mix.size();
      mix.insert(mix.end(), sb.mono.begin(), sb.mono.end());
    } else if (cf_frames > 0 && cf_frames < sa.mono.size() && cf_frames < sb.mono.size()) {
      const std::size_t pre = sa.mono.size() - cf_frames;
      mix.resize(pre + sb.mono.size(), 0.0f);
      std::copy_n(sa.mono.begin(), pre, mix.begin());
      for (std::size_t i = 0; i < cf_frames; ++i) {
        const float alpha = static_cast<float>(i) / static_cast<float>(cf_frames);
        const float ga = std::cos(alpha * static_cast<float>(std::numbers::pi) * 0.5f);
        const float gb = std::sin(alpha * static_cast<float>(std::numbers::pi) * 0.5f);
        mix[pre + i] = std::clamp(ga * sa.mono[pre + i] + gb * sb.mono[i], -0.98f, 0.98f);
      }
      std::copy(sb.mono.begin() + static_cast<std::ptrdiff_t>(cf_frames), sb.mono.end(),
                mix.begin() + static_cast<std::ptrdiff_t>(pre + cf_frames));
      transition_point = pre + cf_frames / 2;
    } else {
      mix.insert(mix.end(), sa.mono.begin(), sa.mono.end());
      transition_point = mix.size();
      mix.insert(mix.end(), sb.mono.begin(), sb.mono.end());
    }

    const auto target_key = beatglass::make_musical_key(b.key_pc, b.key_mode);
    beatglass::MusicalIntelligenceEngine live(kRate, false);
    constexpr std::size_t kChunk = 1024;
    const double chunk_sec = static_cast<double>(kChunk) / static_cast<double>(kRate);
    constexpr double kSustainedSec = 1.5;

    double bpm_streak_start = -1.0;
    double bpm_settle = -1.0;
    double key_streak_start = -1.0;
    double key_settle = -1.0;
    std::string mid_uncertainty = "n/a";
    bool saw_mid_ambiguous_or_provisional = false;
    double final_bpm = 0.0;
    std::optional<beatglass::MusicalKey> final_key_val;

    for (std::size_t pos = 0; pos < mix.size(); pos += kChunk) {
      const std::size_t n = std::min(kChunk, mix.size() - pos);
      live.process(std::span<const float>(mix.data() + pos, n), 1, pos, false);
      const auto te = live.tempo_estimate();
      const auto ts = live.tonal_snapshot();

      if (crossfade_sec > 0.0 && pos + n >= transition_point && pos <= transition_point + cf_frames / 2) {
        if (ts.rolling_key.uncertainty == beatglass::UncertaintyLevel::ambiguous ||
            ts.rolling_key.uncertainty == beatglass::UncertaintyLevel::provisional ||
            ts.rolling_key.uncertainty == beatglass::UncertaintyLevel::unknown) {
          saw_mid_ambiguous_or_provisional = true;
          mid_uncertainty = beatglass::uncertainty_label(ts.rolling_key.uncertainty);
        } else if (mid_uncertainty == "n/a") {
          mid_uncertainty = beatglass::uncertainty_label(ts.rolling_key.uncertainty);
        }
      }
      if (gap_frames > 0 && pos >= sa.mono.size() + kRate && pos < transition_point) {
        mid_uncertainty = beatglass::uncertainty_label(ts.rolling_key.uncertainty);
      }

      if (pos + n > transition_point) {
        const double elapsed = static_cast<double>((pos + n) - transition_point) / kRate;
        const bool bpm_match = te.bpm && std::abs(*te.bpm - b.bpm) / b.bpm <= 0.03;
        if (bpm_match) {
          if (bpm_streak_start < 0.0) bpm_streak_start = elapsed;
          if (bpm_settle < 0.0 && (elapsed - bpm_streak_start + chunk_sec) >= kSustainedSec) {
            bpm_settle = bpm_streak_start;
          }
        } else {
          bpm_streak_start = -1.0;
        }

        const bool key_match = ts.rolling_key.key &&
            beatglass::keys_harmonically_compatible(*ts.rolling_key.key, target_key);
        if (key_match) {
          if (key_streak_start < 0.0) key_streak_start = elapsed;
          if (key_settle < 0.0 && (elapsed - key_streak_start + chunk_sec) >= kSustainedSec) {
            key_settle = key_streak_start;
          }
        } else {
          key_streak_start = -1.0;
        }
      }
      if (te.bpm) final_bpm = *te.bpm;
      if (ts.rolling_key.key) final_key_val = *ts.rolling_key.key;
    }

    const bool bpm_ok = (bpm_settle >= 0.0) && std::abs(final_bpm - b.bpm) / b.bpm <= 0.03;
    const bool exact_ok = final_key_val &&
                          final_key_val->pitch_class == target_key.pitch_class &&
                          final_key_val->mode == target_key.mode;
    const bool compat_ok = final_key_val && beatglass::keys_harmonically_compatible(*final_key_val, target_key);
    if (bpm_ok) ++transitions_bpm_ok;
    if (exact_ok) ++transitions_key_exact;
    if (compat_ok) ++transitions_key_compat;
    if (is_clashing_fade && saw_mid_ambiguous_or_provisional) clashing_fade_uncertain = true;

    const std::string final_key = final_key_val
        ? (final_key_val->label + " (" + final_key_val->camelot + ")")
        : "Unknown";
    std::cout << "| " << label << " | " << std::fixed << std::setprecision(1) << b.bpm
              << " | " << final_bpm << " | "
              << (bpm_settle >= 0.0 ? (std::to_string(bpm_settle).substr(0, 4) + " s") : "unsettled")
              << " | " << target_key.label << " (" << target_key.camelot << ") | "
              << final_key << " | " << (exact_ok ? "yes" : "no") << " | "
              << (key_settle >= 0.0 ? (std::to_string(key_settle).substr(0, 4) + " s") : "unsettled")
              << " | " << mid_uncertainty << " |\n";
  };

  run_transition("Hard Cut (124 Am -> 128 C)", corpus[0], corpus[3], 0.0, 0.0);
  run_transition("Beatmatched Harmonic Fade (124 Am -> 124 Em)", corpus[0],
                 {"Track B", "House", 124.0, 4, MusicalMode::minor, 440.0,
                  {{4, MusicalMode::minor, 4}, {0, MusicalMode::major, 4}, {7, MusicalMode::major, 4}, {2, MusicalMode::major, 4}}, 2},
                 4.0, 0.0);
  run_transition("Clashing Fade (128 C -> 124 F#)", corpus[3],
                 {"Clash B", "Techno", 124.0, 6, MusicalMode::major, 440.0,
                  {{6, MusicalMode::major, 4}, {1, MusicalMode::major, 4}, {11, MusicalMode::major, 4}, {3, MusicalMode::minor, 4}}, 2},
                 4.0, 0.0, true);
  run_transition("Tempo Ramp + Key Change (118 Em -> 128 Dm)", corpus[1], corpus[2], 3.0, 0.0);
  run_transition("Breakdown Silence -> Drop (124 Am)", corpus[0], corpus[0], 0.0, 2.0);

  // Section 3: Honest Uncertainty Verification (strictly asserted)
  std::cout << "\n## 3. Honest Uncertainty (Negative Controls)\n\n";
  std::cout << "| Control Signal | Key Label | Key Uncertainty | Tempo BPM | Tempo Uncertainty |\n";
  std::cout << "| --- | --- | --- | --- | --- |\n";

  bool controls_ok = true;
  auto run_control = [&](const std::string& name, const std::vector<float>& pcm,
                         bool expect_no_tempo, double expected_bpm = 0.0) {
    beatglass::MusicalIntelligenceEngine eng(kRate, true);
    eng.process(pcm, 1, 0, false);
    const auto r = eng.finalize_track("WAV", 1, pcm.size());
    std::cout << "| " << name << " | "
              << (r.track_key.key ? r.track_key.key->label : "Unknown") << " | "
              << beatglass::uncertainty_label(r.track_key.uncertainty) << " | "
              << (r.bpm ? std::to_string(static_cast<int>(std::lround(*r.bpm))) : "Unknown") << " | "
              << beatglass::uncertainty_label(r.tempo_uncertainty) << " |\n";
    if (r.track_key.key.has_value() || r.track_key.uncertainty != beatglass::UncertaintyLevel::unknown) {
      controls_ok = false;
    }
    if (expect_no_tempo && r.bpm.has_value()) {
      controls_ok = false;
    }
    if (!expect_no_tempo && (!r.bpm.has_value() || std::abs(*r.bpm - expected_bpm) / expected_bpm > 0.03)) {
      controls_ok = false;
    }
  };

  run_control("Pure Silence (4s)", std::vector<float>(kRate * 4, 0.0f), true);
  {
    std::mt19937 rng(99);
    std::uniform_real_distribution<float> dist(-0.25f, 0.25f);
    std::vector<float> noise(kRate * 6);
    for (float& s : noise) s = dist(rng);
    run_control("Broadband White Noise (6s)", noise, true);
  }
  {
    AnnotatedTrack drums_only{"Drums Only", "Techno", 126.0, 0, MusicalMode::major, 440.0,
                              {{0, MusicalMode::major, 16}}, 1, true, false};
    run_control("Percussion Only (126 BPM, no harmony)", render_track(drums_only, 77).mono, false, 126.0);
  }

  // Exit non-zero if corpus, transition, or negative-control quality gates fail.
  const bool pass = (tempo_ok >= 10) && (octave_errors <= 1) && (key_camelot_compat >= 10) &&
                    ((chord_acc_sum / corpus.size()) >= 75.0) &&
                    (transitions_bpm_ok == 5) && (transitions_key_exact >= 3) &&
                    (transitions_key_compat == 5) && clashing_fade_uncertain && controls_ok;
  return pass ? 0 : 1;
}
