#include "analysis_presentation.hpp"
#include "beatglass/core/harmony.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#include <QVariantMap>
#include <cmath>

void AnalysisPresentation::clear() {
  has_result_ = false;
  bpm_ = QStringLiteral("\u2014");
  bpm_value_ = 0.0;
  key_ = QStringLiteral("\u2014");
  short_key_ = QStringLiteral("\u2014");
  camelot_.clear();
  alternative_key_.clear();
  alternative_camelot_.clear();
  harmony_uncertainty_ = QStringLiteral("unknown");
  tempo_uncertainty_ = QStringLiteral("unknown");
  format_.clear();
  sample_rate_ = 44100;
  duration_seconds_ = 0.0;
  beats_ = 0;
  frames_ = 0;
  beat_list_.clear();
  chord_list_.clear();
  waveform_list_.clear();
  spectrum_list_.clear();
  emit changed();
}

void AnalysisPresentation::publish(const beatglass::Snapshot& s) {
  has_result_ = true;
  if (s.bpm && std::isfinite(*s.bpm) && *s.bpm > 0.0f) {
    bpm_ = QString::number(*s.bpm, 'f', 1);
    bpm_value_ = static_cast<double>(*s.bpm);
  } else {
    bpm_ = QStringLiteral("\u2014");
    bpm_value_ = 0.0;
  }
  if (s.key_candidates.empty() || s.key_candidates.front().label.empty()) {
    key_ = QStringLiteral("\u2014");
    short_key_ = QStringLiteral("\u2014");
    camelot_.clear();
  } else {
    key_ = QString::fromStdString(s.key_candidates.front().label);
    if (const auto parsed = beatglass::parse_musical_key(s.key_candidates.front().label)) {
      short_key_ = QString::fromStdString(parsed->short_label);
      camelot_ = s.camelot_key ? QString::fromStdString(*s.camelot_key)
                               : QString::fromStdString(parsed->camelot);
    } else {
      short_key_ = key_;
      camelot_ = s.camelot_key ? QString::fromStdString(*s.camelot_key) : QString{};
    }
  }
  alternative_key_ = s.alternative_key ? QString::fromStdString(*s.alternative_key) : QString{};
  alternative_camelot_ = s.alternative_camelot ? QString::fromStdString(*s.alternative_camelot) : QString{};
  harmony_uncertainty_ = s.harmony_uncertainty.empty()
      ? QStringLiteral("unknown") : QString::fromStdString(s.harmony_uncertainty);
  tempo_uncertainty_ = s.tempo_uncertainty.empty()
      ? QStringLiteral("unknown") : QString::fromStdString(s.tempo_uncertainty);
  sample_rate_ = s.sample_rate > 0 ? static_cast<int>(s.sample_rate) : 44100;
  beats_ = s.beats.size();
  frames_ = s.observed_through.frame;
  duration_seconds_ = sample_rate_ > 0 ? static_cast<double>(frames_) / static_cast<double>(sample_rate_) : 0.0;

  beat_list_.clear();
  beat_list_.reserve(static_cast<int>(s.beats.size()));
  for (const auto& b : s.beats) {
    beat_list_.push_back(QVariant::fromValue<qulonglong>(b.time.frame));
  }

  chord_list_.clear();
  chord_list_.reserve(static_cast<int>(s.chords.size()));
  const double sr = static_cast<double>(sample_rate_);
  for (const auto& c : s.chords) {
    QVariantMap item;
    item.insert(QStringLiteral("label"), QString::fromStdString(c.chord.label));
    item.insert(QStringLiteral("startFrame"), QVariant::fromValue<qulonglong>(c.start.frame));
    item.insert(QStringLiteral("endFrame"), QVariant::fromValue<qulonglong>(c.end.frame));
    item.insert(QStringLiteral("startSeconds"), static_cast<double>(c.start.frame) / sr);
    item.insert(QStringLiteral("endSeconds"), static_cast<double>(c.end.frame) / sr);
    item.insert(QStringLiteral("score"), static_cast<double>(c.chord.score));
    chord_list_.push_back(item);
  }

  waveform_list_.clear();
  spectrum_list_.clear();
  emit changed();
}

void AnalysisPresentation::publishTrackAnalysis(const beatglass::TrackAnalysisResult& r) {
  has_result_ = true;
  if (r.bpm && std::isfinite(*r.bpm) && *r.bpm > 0.0f) {
    bpm_ = QString::number(*r.bpm, 'f', 1);
    bpm_value_ = static_cast<double>(*r.bpm);
  } else {
    bpm_ = QStringLiteral("\u2014");
    bpm_value_ = 0.0;
  }
  if (r.track_key.key) {
    key_ = QString::fromStdString(r.track_key.key->label);
    short_key_ = QString::fromStdString(r.track_key.key->short_label);
    camelot_ = QString::fromStdString(r.track_key.key->camelot);
  } else {
    key_ = QStringLiteral("Unknown");
    short_key_ = QStringLiteral("\u2014");
    camelot_.clear();
  }
  if (r.track_key.alternative) {
    alternative_key_ = QString::fromStdString(r.track_key.alternative->label);
    alternative_camelot_ = QString::fromStdString(r.track_key.alternative->camelot);
  } else {
    alternative_key_.clear();
    alternative_camelot_.clear();
  }
  harmony_uncertainty_ = QString::fromStdString(beatglass::uncertainty_label(r.track_key.uncertainty));
  tempo_uncertainty_ = QString::fromStdString(beatglass::uncertainty_label(r.tempo_uncertainty));
  format_ = QString::fromStdString(r.format);
  sample_rate_ = r.sample_rate > 0 ? static_cast<int>(r.sample_rate) : 44100;
  duration_seconds_ = r.duration_seconds;
  beats_ = r.beat_frames.size();
  frames_ = r.total_frames;

  beat_list_.clear();
  beat_list_.reserve(static_cast<int>(r.beat_frames.size()));
  for (const auto bf : r.beat_frames) {
    beat_list_.push_back(QVariant::fromValue<qulonglong>(bf));
  }

  chord_list_.clear();
  chord_list_.reserve(static_cast<int>(r.chords.size()));
  const double sr = static_cast<double>(sample_rate_);
  for (const auto& c : r.chords) {
    QVariantMap item;
    item.insert(QStringLiteral("label"), QString::fromStdString(c.chord.label));
    item.insert(QStringLiteral("startFrame"), QVariant::fromValue<qulonglong>(c.start.frame));
    item.insert(QStringLiteral("endFrame"), QVariant::fromValue<qulonglong>(c.end.frame));
    item.insert(QStringLiteral("startSeconds"), static_cast<double>(c.start.frame) / sr);
    item.insert(QStringLiteral("endSeconds"), static_cast<double>(c.end.frame) / sr);
    item.insert(QStringLiteral("score"), static_cast<double>(c.chord.score));
    chord_list_.push_back(item);
  }

  waveform_list_.clear();
  waveform_list_.reserve(static_cast<int>(r.waveform.size()));
  for (const auto& b : r.waveform) {
    QVariantList pair;
    pair.reserve(2);
    pair.push_back(static_cast<double>(b.minimum));
    pair.push_back(static_cast<double>(b.maximum));
    waveform_list_.push_back(pair);
  }
  spectrum_list_.clear();
  spectrum_list_.reserve(static_cast<int>(r.spectrum.size()));
  for (float m : r.spectrum) {
    spectrum_list_.push_back(static_cast<double>(m));
  }
  emit changed();
}

bool AnalysisPresentation::publishJson(const QString& json) {
  const auto parsed = beatglass::deserialize_track_analysis_json(json.toStdString());
  if (!parsed) return false;
  publishTrackAnalysis(*parsed);
  return true;
}

int AnalysisPresentation::chordIndexAtFrame(qulonglong frame) const {
  for (int i = 0; i < chord_list_.size(); ++i) {
    const auto m = chord_list_[i].toMap();
    const auto s = m.value(QStringLiteral("startFrame")).toULongLong();
    const auto e = m.value(QStringLiteral("endFrame")).toULongLong();
    if (frame >= s && frame < e) return i;
  }
  if (!chord_list_.isEmpty()) {
    const auto last = chord_list_.last().toMap();
    if (frame >= last.value(QStringLiteral("startFrame")).toULongLong()) {
      return chord_list_.size() - 1;
    }
  }
  return -1;
}

QString AnalysisPresentation::chordLabelAtFrame(qulonglong frame) const {
  const int idx = chordIndexAtFrame(frame);
  if (idx < 0 || idx >= chord_list_.size()) return QStringLiteral("\u2014");
  return chord_list_[idx].toMap().value(QStringLiteral("label")).toString();
}
