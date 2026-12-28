#pragma once
#include "beatglass/core/musical_intelligence.hpp"
#include "beatglass/core/results.hpp"
#include <QObject>
#include <QString>
#include <QVariantList>

/** GUI-thread presentation bridge for track-level offline analysis results.
 * Exposes BPM, validated track key + Camelot + alternative, honest uncertainty,
 * beat grid, and seekable timestamped chord segments to QML Track Details.
 */
class AnalysisPresentation final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool hasResult READ hasResult NOTIFY changed)
  Q_PROPERTY(QString bpm READ bpm NOTIFY changed)
  Q_PROPERTY(double bpmValue READ bpmValue NOTIFY changed)
  Q_PROPERTY(QString key READ key NOTIFY changed)
  Q_PROPERTY(QString shortKey READ shortKey NOTIFY changed)
  Q_PROPERTY(QString camelot READ camelot NOTIFY changed)
  Q_PROPERTY(QString alternativeKey READ alternativeKey NOTIFY changed)
  Q_PROPERTY(QString alternativeCamelot READ alternativeCamelot NOTIFY changed)
  Q_PROPERTY(QString harmonyUncertainty READ harmonyUncertainty NOTIFY changed)
  Q_PROPERTY(QString tempoUncertainty READ tempoUncertainty NOTIFY changed)
  Q_PROPERTY(QString format READ format NOTIFY changed)
  Q_PROPERTY(int sampleRate READ sampleRate NOTIFY changed)
  Q_PROPERTY(double durationSeconds READ durationSeconds NOTIFY changed)
  Q_PROPERTY(qulonglong beatCount READ beatCount NOTIFY changed)
  Q_PROPERTY(qulonglong observedFrames READ observedFrames NOTIFY changed)
  Q_PROPERTY(QVariantList beats READ beats NOTIFY changed)
  Q_PROPERTY(QVariantList chords READ chords NOTIFY changed)
  Q_PROPERTY(QVariantList waveform READ waveform NOTIFY changed)
  Q_PROPERTY(QVariantList spectrum READ spectrum NOTIFY changed)

public:
  using QObject::QObject;
  /** Publish a live/generic Snapshot into the track presentation fields. */
  void publish(const beatglass::Snapshot&);
  /** Publish a full offline TrackAnalysisResult with Camelot key, beats, and chord segments. */
  void publishTrackAnalysis(const beatglass::TrackAnalysisResult& result);
  /** Parse and publish a serialized TrackAnalysisResult JSON string; returns true on success. */
  Q_INVOKABLE bool publishJson(const QString& json);
  /** Clear all track presentation fields back to the empty/unknown state. */
  Q_INVOKABLE void clear();
  /** Return the chord segment index covering frame, or -1 if none matches. */
  Q_INVOKABLE int chordIndexAtFrame(qulonglong frame) const;
  /** Return the chord label covering frame, or an em dash if none matches. */
  Q_INVOKABLE QString chordLabelAtFrame(qulonglong frame) const;

  bool hasResult() const noexcept { return has_result_; }
  QString bpm() const { return bpm_; }
  double bpmValue() const noexcept { return bpm_value_; }
  QString key() const { return key_; }
  QString shortKey() const { return short_key_; }
  QString camelot() const { return camelot_; }
  QString alternativeKey() const { return alternative_key_; }
  QString alternativeCamelot() const { return alternative_camelot_; }
  QString harmonyUncertainty() const { return harmony_uncertainty_; }
  QString tempoUncertainty() const { return tempo_uncertainty_; }
  QString format() const { return format_; }
  int sampleRate() const noexcept { return sample_rate_; }
  double durationSeconds() const noexcept { return duration_seconds_; }
  qulonglong beatCount() const noexcept { return beats_; }
  qulonglong observedFrames() const noexcept { return frames_; }
  QVariantList beats() const { return beat_list_; }
  QVariantList chords() const { return chord_list_; }
  QVariantList waveform() const { return waveform_list_; }
  QVariantList spectrum() const { return spectrum_list_; }

signals:
  void changed();

private:
  bool has_result_{false};
  QString bpm_{QStringLiteral("\u2014")};
  double bpm_value_{0.0};
  QString key_{QStringLiteral("\u2014")};
  QString short_key_{QStringLiteral("\u2014")};
  QString camelot_;
  QString alternative_key_;
  QString alternative_camelot_;
  QString harmony_uncertainty_{QStringLiteral("unknown")};
  QString tempo_uncertainty_{QStringLiteral("unknown")};
  QString format_;
  int sample_rate_{44100};
  double duration_seconds_{0.0};
  qulonglong beats_{};
  qulonglong frames_{};
  QVariantList beat_list_;
  QVariantList chord_list_;
  QVariantList waveform_list_;
  QVariantList spectrum_list_;
};
