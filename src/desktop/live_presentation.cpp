#include "live_presentation.hpp"
#include "beatglass/core/harmony.hpp"
#include <QVariantMap>
#include <algorithm>
#include <cmath>
#include <utility>

LivePresentation::LivePresentation(QObject* parent) : QObject(parent) {}

bool LivePresentation::apply(beatglass::PresentationUpdate update) {
  if (!gate_.apply(std::move(update))) return false;
  status_ = QStringLiteral("Stopped");
  tempo_ = key_ = short_key_ = chord_ = QStringLiteral("\u2014");
  camelot_.clear();
  alternative_key_.clear();
  alternative_camelot_.clear();
  recent_chords_.clear();
  beat_phase_ = 0.0;
  signal_level_ = 0.0;
  harmony_uncertainty_ = QStringLiteral("unknown");
  tempo_uncertainty_ = QStringLiteral("unknown");

  if (const auto snapshot = gate_.current()) {
    switch (snapshot->state) {
      case beatglass::TrackingState::stopped: status_ = QStringLiteral("Stopped"); break;
      case beatglass::TrackingState::silent: status_ = QStringLiteral("Silent"); break;
      case beatglass::TrackingState::acquiring: status_ = QStringLiteral("Acquiring"); break;
      case beatglass::TrackingState::tracking: status_ = QStringLiteral("Tracking"); break;
      case beatglass::TrackingState::reacquiring: status_ = QStringLiteral("Reacquiring"); break;
      case beatglass::TrackingState::error: status_ = QStringLiteral("Error"); break;
    }
    signal_level_ = std::clamp(static_cast<double>(snapshot->signal_level), 0.0, 1.0);
    if (snapshot->state != beatglass::TrackingState::tracking) {
      emit changed();
      return true;
    }
    if (snapshot->bpm && std::isfinite(*snapshot->bpm) && *snapshot->bpm > 0.0f) {
      tempo_ = QString::number(*snapshot->bpm, 'f', 1);
    }
    beat_phase_ = std::clamp(static_cast<double>(snapshot->beat_phase), 0.0, 0.9999);
    if (!snapshot->harmony_uncertainty.empty()) {
      harmony_uncertainty_ = QString::fromStdString(snapshot->harmony_uncertainty);
    }
    if (!snapshot->tempo_uncertainty.empty()) {
      tempo_uncertainty_ = QString::fromStdString(snapshot->tempo_uncertainty);
    }

    if (!snapshot->key_candidates.empty() && !snapshot->key_candidates.front().label.empty()) {
      const auto& primary = snapshot->key_candidates.front().label;
      key_ = QString::fromStdString(primary);
      if (const auto parsed = beatglass::parse_musical_key(primary)) {
        short_key_ = QString::fromStdString(parsed->short_label);
        camelot_ = snapshot->camelot_key ? QString::fromStdString(*snapshot->camelot_key)
                                         : QString::fromStdString(parsed->camelot);
      } else {
        short_key_ = key_;
        if (snapshot->camelot_key) camelot_ = QString::fromStdString(*snapshot->camelot_key);
      }
    }
    if (snapshot->alternative_key && !snapshot->alternative_key->empty()) {
      alternative_key_ = QString::fromStdString(*snapshot->alternative_key);
    } else if (snapshot->key_candidates.size() >= 2 && !snapshot->key_candidates[1].label.empty()) {
      alternative_key_ = QString::fromStdString(snapshot->key_candidates[1].label);
    }
    if (snapshot->alternative_camelot && !snapshot->alternative_camelot->empty()) {
      alternative_camelot_ = QString::fromStdString(*snapshot->alternative_camelot);
    } else if (!alternative_key_.isEmpty()) {
      if (const auto parsed = beatglass::parse_musical_key(alternative_key_.toStdString())) {
        alternative_camelot_ = QString::fromStdString(parsed->camelot);
      }
    }

    if (!snapshot->chords.empty() && !snapshot->chords.back().chord.label.empty()) {
      chord_ = QString::fromStdString(snapshot->chords.back().chord.label);
      const double sr = snapshot->sample_rate > 0 ? static_cast<double>(snapshot->sample_rate) : 44100.0;
      const std::size_t count = snapshot->chords.size();
      const std::size_t begin = count > 8 ? count - 8 : 0;
      recent_chords_.reserve(static_cast<int>(count - begin));
      for (std::size_t i = begin; i < count; ++i) {
        const auto& seg = snapshot->chords[i];
        QVariantMap item;
        item.insert(QStringLiteral("label"), QString::fromStdString(seg.chord.label));
        item.insert(QStringLiteral("startFrame"), QVariant::fromValue<qulonglong>(seg.start.frame));
        item.insert(QStringLiteral("endFrame"), QVariant::fromValue<qulonglong>(seg.end.frame));
        item.insert(QStringLiteral("startSeconds"), static_cast<double>(seg.start.frame) / sr);
        item.insert(QStringLiteral("endSeconds"), static_cast<double>(seg.end.frame) / sr);
        item.insert(QStringLiteral("score"), static_cast<double>(seg.chord.score));
        item.insert(QStringLiteral("current"), i + 1 == count);
        recent_chords_.push_back(item);
      }
    }
  }
  emit changed();
  return true;
}
