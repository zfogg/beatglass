#include "beatglass/core/track_analysis_codec.hpp"
#include <cpp_yyjson.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace beatglass {
namespace {

UncertaintyLevel parse_uncertainty(std::string_view text) noexcept {
  if (text == "confident") return UncertaintyLevel::confident;
  if (text == "provisional") return UncertaintyLevel::provisional;
  if (text == "ambiguous") return UncertaintyLevel::ambiguous;
  return UncertaintyLevel::unknown;
}

float finite_or_zero(float value) noexcept {
  return std::isfinite(value) ? value : 0.0f;
}

double finite_or_zero(double value) noexcept {
  return std::isfinite(value) ? value : 0.0;
}

struct ChordSegmentDto {
  std::uint64_t s{};
  std::uint64_t e{};
  std::string l;
  float c{};
};

struct TrackAnalysisDto {
  std::uint32_t schema_version{};
  std::string engine_version;
  std::string configuration_id;
  std::string format;
  std::uint32_t sample_rate{};
  std::uint32_t channels{};
  std::uint64_t total_frames{};
  double duration_seconds{};
  std::optional<float> bpm;
  std::string tempo_uncertainty;
  std::optional<std::string> key;
  std::optional<std::string> camelot;
  std::optional<std::string> alternative_key;
  std::optional<std::string> alternative_camelot;
  float key_strength{};
  float key_margin{};
  std::string harmony_uncertainty;
  float tuning_offset_semitones{};
  std::vector<std::uint64_t> beats;
  std::vector<ChordSegmentDto> chords;
  std::vector<std::array<float, 2>> waveform;
  std::vector<float> spectrum;
};

} // namespace

std::string serialize_track_analysis_json(const TrackAnalysisResult& r) {
  TrackAnalysisDto dto;
  dto.schema_version = TrackAnalysisResult::kSchemaVersion;
  dto.engine_version = r.engine_version;
  dto.configuration_id = r.configuration_id;
  dto.format = r.format;
  dto.sample_rate = r.sample_rate;
  dto.channels = r.channels;
  dto.total_frames = r.total_frames;
  dto.duration_seconds = finite_or_zero(r.duration_seconds);
  if (r.bpm && std::isfinite(*r.bpm)) {
    dto.bpm = *r.bpm;
  }
  dto.tempo_uncertainty = uncertainty_label(r.tempo_uncertainty);
  if (r.track_key.key) {
    dto.key = r.track_key.key->label;
    dto.camelot = r.track_key.key->camelot;
  }
  if (r.track_key.alternative) {
    dto.alternative_key = r.track_key.alternative->label;
    dto.alternative_camelot = r.track_key.alternative->camelot;
  }
  dto.key_strength = finite_or_zero(r.track_key.strength);
  dto.key_margin = finite_or_zero(r.track_key.margin);
  dto.harmony_uncertainty = uncertainty_label(r.track_key.uncertainty);
  dto.tuning_offset_semitones = finite_or_zero(r.tuning_offset_semitones);
  dto.beats = r.beat_frames;
  dto.chords.reserve(r.chords.size());
  for (const auto& seg : r.chords) {
    dto.chords.push_back(ChordSegmentDto{
        seg.start.frame,
        seg.end.frame,
        seg.chord.label,
        finite_or_zero(seg.chord.score),
    });
  }
  dto.waveform.reserve(r.waveform.size());
  for (const auto& bucket : r.waveform) {
    dto.waveform.push_back({finite_or_zero(bucket.minimum), finite_or_zero(bucket.maximum)});
  }
  dto.spectrum.reserve(r.spectrum.size());
  for (float mag : r.spectrum) {
    dto.spectrum.push_back(finite_or_zero(mag));
  }
  return yyjson::write(dto);
}

std::optional<TrackAnalysisResult> deserialize_track_analysis_json(std::string_view json) {
  if (json.empty()) return std::nullopt;
  try {
    auto dto = yyjson::read<TrackAnalysisDto>(json);
    if (dto.schema_version != TrackAnalysisResult::kSchemaVersion) {
      return std::nullopt;
    }
    if (!std::isfinite(dto.duration_seconds) ||
        !std::isfinite(dto.key_strength) ||
        !std::isfinite(dto.key_margin) ||
        !std::isfinite(dto.tuning_offset_semitones)) {
      return std::nullopt;
    }
    if (dto.bpm && (!std::isfinite(*dto.bpm) || *dto.bpm <= 0.0f)) {
      return std::nullopt;
    }

    TrackAnalysisResult res;
    res.engine_version = std::move(dto.engine_version);
    res.configuration_id = std::move(dto.configuration_id);
    res.format = std::move(dto.format);
    res.sample_rate = dto.sample_rate;
    res.channels = dto.channels;
    res.total_frames = dto.total_frames;
    res.duration_seconds = dto.duration_seconds;
    res.bpm = dto.bpm;
    res.tempo_uncertainty = parse_uncertainty(dto.tempo_uncertainty);
    if (dto.key && !dto.key->empty()) {
      res.track_key.key = parse_musical_key(*dto.key);
    }
    if (dto.alternative_key && !dto.alternative_key->empty()) {
      res.track_key.alternative = parse_musical_key(*dto.alternative_key);
    }
    res.track_key.strength = dto.key_strength;
    res.track_key.margin = dto.key_margin;
    res.track_key.uncertainty = parse_uncertainty(dto.harmony_uncertainty);
    res.tuning_offset_semitones = dto.tuning_offset_semitones;
    res.beat_frames = std::move(dto.beats);

    res.chords.reserve(dto.chords.size());
    for (auto& seg : dto.chords) {
      if (!std::isfinite(seg.c)) return std::nullopt;
      if (seg.e > seg.s && !seg.l.empty()) {
        res.chords.push_back(ChordSegment{
            EventTime{1, seg.s},
            EventTime{1, seg.e},
            Candidate{std::move(seg.l), seg.c},
        });
      }
    }

    res.waveform.reserve(dto.waveform.size());
    for (const auto& pair : dto.waveform) {
      if (!std::isfinite(pair[0]) || !std::isfinite(pair[1])) return std::nullopt;
      res.waveform.push_back(WaveformBucket{pair[0], pair[1]});
    }

    res.spectrum.reserve(dto.spectrum.size());
    for (float mag : dto.spectrum) {
      if (!std::isfinite(mag)) return std::nullopt;
      res.spectrum.push_back(mag);
    }

    return res;
  } catch (...) {
    return std::nullopt;
  }
}

} // namespace beatglass
