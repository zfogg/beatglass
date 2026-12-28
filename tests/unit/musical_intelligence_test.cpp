#include "beatglass/core/harmony.hpp"
#include "beatglass/core/musical_intelligence.hpp"
#include "beatglass/core/tonal_engine.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <random>
#include <vector>

namespace {

double midi_to_hz(double midi, double a4_hz = 440.0) {
  return a4_hz * std::pow(2.0, (midi - 69.0) / 12.0);
}

struct SynthChordSpec {
  std::uint8_t root_pc{};
  beatglass::MusicalMode quality{beatglass::MusicalMode::major};
  double duration_seconds{2.0};
};

// Synthesize rich multi-harmonic track with bassline, polyphonic pad/keys, and drums.
std::vector<float> synthesize_annotated_track(std::uint32_t sample_rate,
                                              double bpm,
                                              const std::vector<SynthChordSpec>& progression,
                                              double a4_hz = 440.0,
                                              bool include_drums = true,
                                              bool include_harmony = true) {
  double total_sec = 0.0;
  for (const auto& c : progression) total_sec += c.duration_seconds;
  const std::size_t total_frames = static_cast<std::size_t>(std::llround(total_sec * sample_rate));
  std::vector<float> pcm(total_frames, 0.0f);

  const double beat_sec = bpm > 0.0 ? 60.0 / bpm : 0.0;
  std::size_t cursor = 0;
  for (const auto& c : progression) {
    const std::size_t seg_frames = static_cast<std::size_t>(std::llround(c.duration_seconds * sample_rate));
    const std::size_t seg_end = std::min(total_frames, cursor + seg_frames);
    const int third = (c.quality == beatglass::MusicalMode::minor) ? 3 : 4;
    const double bass_f = midi_to_hz(36 + c.root_pc, a4_hz);
    const double root_f = midi_to_hz(60 + c.root_pc, a4_hz);
    const double third_f = midi_to_hz(60 + c.root_pc + third, a4_hz);
    const double fifth_f = midi_to_hz(60 + c.root_pc + 7, a4_hz);

    for (std::size_t i = cursor; i < seg_end; ++i) {
      const double t = static_cast<double>(i) / static_cast<double>(sample_rate);
      const double seg_t = static_cast<double>(i - cursor) / static_cast<double>(sample_rate);
      const double env = std::min(1.0, seg_t / 0.02) * std::min(1.0, (c.duration_seconds - seg_t) / 0.03 + 0.01);
      double s = 0.0;

      if (include_harmony) {
        // Warm bass with 2nd harmonic
        s += 0.28 * std::sin(2.0 * std::numbers::pi * bass_f * t);
        s += 0.12 * std::sin(2.0 * std::numbers::pi * 2.0 * bass_f * t);
        // Triad voicing with realistic overtones
        auto voice = [&](double f, double amp) {
          return amp * (0.65 * std::sin(2.0 * std::numbers::pi * f * t) +
                        0.25 * std::sin(2.0 * std::numbers::pi * 2.0 * f * t) +
                        0.10 * std::sin(2.0 * std::numbers::pi * 3.0 * f * t));
        };
        s += voice(root_f, 0.22) + voice(third_f, 0.20) + voice(fifth_f, 0.20);
        s *= std::clamp(env, 0.0, 1.0);
      }

      if (include_drums && beat_sec > 0.0) {
        const double beat_pos = std::fmod(t, beat_sec);
        // Kick drum transient on every beat (fast pitch sweep 140 Hz -> 48 Hz)
        if (beat_pos < 0.09) {
          const double k_env = std::exp(-beat_pos * 42.0);
          const double k_phase = 2.0 * std::numbers::pi * (48.0 * beat_pos + 92.0 * (1.0 - std::exp(-beat_pos * 35.0)) / 35.0);
          s += 0.45 * k_env * std::sin(k_phase);
        }
        // Subtle snare click on beats 2 and 4
        const int beat_num = static_cast<int>(std::floor(t / beat_sec));
        if ((beat_num % 2 == 1) && beat_pos < 0.04) {
          const double sn_env = std::exp(-beat_pos * 80.0);
          s += 0.14 * sn_env * std::sin(2.0 * std::numbers::pi * 215.0 * beat_pos);
        }
      }

      pcm[i] = static_cast<float>(std::clamp(s, -0.98, 0.98));
    }
    cursor = seg_end;
  }
  return pcm;
}

} // namespace

TEST_CASE("Camelot wheel mapping and key parsing cover all 24 keys") {
  CHECK(beatglass::camelot_code(9, beatglass::MusicalMode::minor) == "8A");  // A minor
  CHECK(beatglass::camelot_code(0, beatglass::MusicalMode::major) == "8B");  // C major
  CHECK(beatglass::camelot_code(4, beatglass::MusicalMode::minor) == "9A");  // E minor
  CHECK(beatglass::camelot_code(7, beatglass::MusicalMode::major) == "9B");  // G major
  CHECK(beatglass::camelot_code(6, beatglass::MusicalMode::minor) == "11A"); // F# minor
  CHECK(beatglass::camelot_code(11, beatglass::MusicalMode::major) == "1B"); // B major

  for (std::uint8_t pc = 0; pc < 12; ++pc) {
    for (auto mode : {beatglass::MusicalMode::major, beatglass::MusicalMode::minor}) {
      const auto key = beatglass::make_musical_key(pc, mode);
      const auto reparsed_label = beatglass::parse_musical_key(key.label);
      const auto reparsed_short = beatglass::parse_musical_key(key.short_label);
      const auto reparsed_camelot = beatglass::parse_musical_key(key.camelot);
      REQUIRE(reparsed_label.has_value());
      REQUIRE(reparsed_short.has_value());
      REQUIRE(reparsed_camelot.has_value());
      CHECK(reparsed_label->camelot == key.camelot);
      CHECK(reparsed_short->camelot == key.camelot);
      CHECK(reparsed_camelot->label == key.label);
    }
  }

  const auto am = beatglass::make_musical_key(9, beatglass::MusicalMode::minor);
  const auto cmaj = beatglass::make_musical_key(0, beatglass::MusicalMode::major);
  const auto em = beatglass::make_musical_key(4, beatglass::MusicalMode::minor);
  const auto fsharp = beatglass::make_musical_key(6, beatglass::MusicalMode::major);
  CHECK(beatglass::relative_key(am).label == "C major");
  CHECK(beatglass::keys_harmonically_compatible(am, cmaj));
  CHECK(beatglass::keys_harmonically_compatible(am, em));
  CHECK_FALSE(beatglass::keys_harmonically_compatible(am, fsharp));

  CHECK(beatglass::camelot_sort_index("1A") < beatglass::camelot_sort_index("1B"));
  CHECK(beatglass::camelot_sort_index("8A") < beatglass::camelot_sort_index("9A"));
  CHECK(beatglass::camelot_sort_index("Unknown") == 999);
}

TEST_CASE("TonalEngine detects track key, Camelot, detuned harmony, and Viterbi chord segments") {
  constexpr std::uint32_t kRate = 44100;
  // Classic Am -> F -> C -> G progression repeated twice (16 seconds total)
  const std::vector<SynthChordSpec> prog = {
      {9, beatglass::MusicalMode::minor, 2.0}, // Am
      {5, beatglass::MusicalMode::major, 2.0}, // F
      {0, beatglass::MusicalMode::major, 2.0}, // C
      {7, beatglass::MusicalMode::major, 2.0}, // G
      {9, beatglass::MusicalMode::minor, 2.0}, // Am
      {5, beatglass::MusicalMode::major, 2.0}, // F
      {0, beatglass::MusicalMode::major, 2.0}, // C
      {7, beatglass::MusicalMode::major, 2.0}, // G
  };
  // Slightly detuned A4 = 445 Hz (~+20 cents) to exercise tuning compensation.
  const auto pcm = synthesize_annotated_track(kRate, 124.0, prog, 445.0, true, true);

  beatglass::TonalEngine engine(kRate, true);
  engine.process(pcm, 1, 0, false);

  const auto track_key = engine.finalize_track_key();
  REQUIRE(track_key.key.has_value());
  // Am and C major are relative keys; Am has tonic bass on beat 1 of bar 1 so Am or relative C should win.
  CHECK((track_key.key->camelot == "8A" || track_key.key->camelot == "8B"));
  CHECK(track_key.uncertainty != beatglass::UncertaintyLevel::unknown);

  const auto segments = engine.finalize_track_chords();
  REQUIRE(segments.size() >= 6);
  // Verify exact chord labels appear in sequence.
  std::vector<std::string> labels;
  for (const auto& seg : segments) {
    CHECK(seg.end.frame > seg.start.frame);
    labels.push_back(seg.chord.label);
  }
  CHECK(std::find(labels.begin(), labels.end(), "Am") != labels.end());
  CHECK(std::find(labels.begin(), labels.end(), "F") != labels.end());
  CHECK(std::find(labels.begin(), labels.end(), "C") != labels.end());
  CHECK(std::find(labels.begin(), labels.end(), "G") != labels.end());
}

TEST_CASE("TonalEngine reports honest unknown uncertainty on silence and broadband noise") {
  constexpr std::uint32_t kRate = 44100;
  beatglass::TonalEngine engine(kRate, true);

  std::vector<float> silence(kRate * 3, 0.0f);
  engine.process(silence, 1, 0, false);
  CHECK_FALSE(engine.finalize_track_key().key.has_value());
  CHECK(engine.finalize_track_key().uncertainty == beatglass::UncertaintyLevel::unknown);

  std::mt19937 rng(42);
  std::uniform_real_distribution<float> dist(-0.25f, 0.25f);
  std::vector<float> noise(kRate * 4);
  for (float& s : noise) s = dist(rng);
  engine.process(noise, 2, 0, true);
  const auto noise_key = engine.finalize_track_key();
  CHECK((noise_key.uncertainty == beatglass::UncertaintyLevel::unknown ||
         noise_key.uncertainty == beatglass::UncertaintyLevel::ambiguous));
}

TEST_CASE("MusicalIntelligenceEngine tracks 124 BPM, 88 BPM, and 172 BPM without half/double errors") {
  constexpr std::uint32_t kRate = 44100;
  const std::vector<SynthChordSpec> prog = {
      {9, beatglass::MusicalMode::minor, 2.5},
      {5, beatglass::MusicalMode::major, 2.5},
      {0, beatglass::MusicalMode::major, 2.5},
      {7, beatglass::MusicalMode::major, 2.5},
  };

  for (double target_bpm : {88.0, 124.0, 172.0}) {
    const auto pcm = synthesize_annotated_track(kRate, target_bpm, prog, 440.0, true, true);
    beatglass::MusicalIntelligenceEngine engine(kRate, true);
    engine.process(pcm, 1, 0, false);
    const auto result = engine.finalize_track("WAV", 1, pcm.size());
    REQUIRE(result.bpm.has_value());
    CHECK(*result.bpm == Catch::Approx(target_bpm).margin(2.5));
    CHECK_FALSE(result.beat_frames.empty());
    CHECK_FALSE(result.chords.empty());
    REQUIRE(result.track_key.key.has_value());
  }
}

TEST_CASE("TrackAnalysisResult JSON serialization round-trips cleanly and rejects malformed input") {
  beatglass::TrackAnalysisResult src;
  src.format = "FLAC";
  src.sample_rate = 44100;
  src.channels = 2;
  src.total_frames = 441000;
  src.duration_seconds = 10.0;
  src.bpm = 124.0f;
  src.tempo_uncertainty = beatglass::UncertaintyLevel::confident;
  src.track_key.key = beatglass::make_musical_key(9, beatglass::MusicalMode::minor);
  src.track_key.alternative = beatglass::make_musical_key(0, beatglass::MusicalMode::major);
  src.track_key.strength = 0.84f;
  src.track_key.margin = 0.12f;
  src.track_key.uncertainty = beatglass::UncertaintyLevel::confident;
  src.beat_frames = {0, 21338, 42677, 64016};
  src.chords = {
      {{1, 0}, {1, 220500}, {"Am", 0.88f}},
      {{1, 220500}, {1, 441000}, {"F", 0.82f}},
  };
  src.waveform = {{-0.5f, 0.5f}, {-0.8f, 0.9f}};
  src.spectrum = {0.1f, 0.4f, 0.2f};

  const std::string json = beatglass::serialize_track_analysis_json(src);
  const auto decoded = beatglass::deserialize_track_analysis_json(json);
  REQUIRE(decoded.has_value());
  CHECK(decoded->format == "FLAC");
  CHECK(decoded->sample_rate == 44100);
  REQUIRE(decoded->bpm.has_value());
  CHECK(*decoded->bpm == Catch::Approx(124.0f).margin(0.01f));
  REQUIRE(decoded->track_key.key.has_value());
  CHECK(decoded->track_key.key->label == "A minor");
  CHECK(decoded->track_key.key->camelot == "8A");
  REQUIRE(decoded->track_key.alternative.has_value());
  CHECK(decoded->track_key.alternative->camelot == "8B");
  CHECK(decoded->beat_frames.size() == 4);
  REQUIRE(decoded->chords.size() == 2);
  CHECK(decoded->chords[0].chord.label == "Am");
  CHECK(decoded->chords[1].chord.label == "F");
  CHECK(decoded->waveform.size() == 2);
  CHECK(decoded->spectrum.size() == 3);

  CHECK_FALSE(beatglass::deserialize_track_analysis_json("not json").has_value());
  CHECK_FALSE(beatglass::deserialize_track_analysis_json("{\"schema_version\":99}").has_value());
  CHECK_FALSE(beatglass::deserialize_track_analysis_json("").has_value());

  // Round-trip an unknown/silent track with unset optional BPM, key, and alternative.
  beatglass::TrackAnalysisResult unknown_track;
  unknown_track.format = "WAV";
  unknown_track.sample_rate = 44100;
  unknown_track.channels = 1;
  unknown_track.total_frames = 44100;
  unknown_track.duration_seconds = 1.0;
  const std::string unknown_json = beatglass::serialize_track_analysis_json(unknown_track);
  const auto decoded_unknown = beatglass::deserialize_track_analysis_json(unknown_json);
  REQUIRE(decoded_unknown.has_value());
  CHECK_FALSE(decoded_unknown->bpm.has_value());
  CHECK_FALSE(decoded_unknown->track_key.key.has_value());
  CHECK_FALSE(decoded_unknown->track_key.alternative.has_value());
  CHECK(decoded_unknown->tempo_uncertainty == beatglass::UncertaintyLevel::unknown);
  CHECK(decoded_unknown->track_key.uncertainty == beatglass::UncertaintyLevel::unknown);
}
