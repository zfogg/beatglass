#pragma once
#include "beatglass/core/presentation_gate.hpp"
#include <QObject>
#include <QString>
#include <QVariantList>

/**
 * GUI-thread-owned presentation of revisioned immutable live snapshots.
 *
 * A producer must deliver updates to this object's thread in accordance with
 * PresentationGate's revision and lifetime contract. apply() does not queue
 * across threads. A clear removes all displayed estimates; recreating this
 * object requires draining old updates or guarding them with a session ID.
 * Only tracking snapshots expose estimates; all other states clear labels.
 */
class LivePresentation : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString status READ status NOTIFY changed)
  Q_PROPERTY(QString tempo READ tempo NOTIFY changed)
  Q_PROPERTY(QString key READ key NOTIFY changed)
  Q_PROPERTY(QString shortKey READ shortKey NOTIFY changed)
  Q_PROPERTY(QString camelot READ camelot NOTIFY changed)
  Q_PROPERTY(QString alternativeKey READ alternativeKey NOTIFY changed)
  Q_PROPERTY(QString alternativeCamelot READ alternativeCamelot NOTIFY changed)
  Q_PROPERTY(QString chord READ chord NOTIFY changed)
  Q_PROPERTY(QVariantList recentChords READ recentChords NOTIFY changed)
  Q_PROPERTY(double beatPhase READ beatPhase NOTIFY changed)
  Q_PROPERTY(double signalLevel READ signalLevel NOTIFY changed)
  Q_PROPERTY(QString harmonyUncertainty READ harmonyUncertainty NOTIFY changed)
  Q_PROPERTY(QString tempoUncertainty READ tempoUncertainty NOTIFY changed)
public:
  /** Construct on the owning GUI thread; parent, if any, has the same thread. */
  explicit LivePresentation(QObject* parent = nullptr);
  /** Apply a newer value or clear. Returns false for an older or duplicate revision. */
  bool apply(beatglass::PresentationUpdate update);
  /** Current tracking state label; initially and after clear, "Stopped". */
  QString status() const { return status_; }
  /** Current BPM, or an em dash if unavailable. */
  QString tempo() const { return tempo_; }
  /** First key candidate label (e.g. "A minor"), or an em dash if unavailable. */
  QString key() const { return key_; }
  /** Compact key label (e.g. "Am"), or an em dash if unavailable. */
  QString shortKey() const { return short_key_; }
  /** Camelot wheel code (e.g. "8A"), or empty if unavailable. */
  QString camelot() const { return camelot_; }
  /** Alternative/relative key label (e.g. "C major"), or empty if unavailable. */
  QString alternativeKey() const { return alternative_key_; }
  /** Camelot code for the alternative key, or empty if unavailable. */
  QString alternativeCamelot() const { return alternative_camelot_; }
  /** Most recent chord label, or an em dash if unavailable. */
  QString chord() const { return chord_; }
  /** Recent timestamped chord trail for live DJ and overlay strips. */
  QVariantList recentChords() const { return recent_chords_; }
  /** Current beat phase in [0.0, 1.0) locked to the live beat grid. */
  double beatPhase() const noexcept { return beat_phase_; }
  /** Normalized recent RMS activity level in [0.0, 1.0]. */
  double signalLevel() const noexcept { return signal_level_; }
  /** Honest harmony uncertainty tier ("unknown", "ambiguous", "provisional", "confident"). */
  QString harmonyUncertainty() const { return harmony_uncertainty_; }
  /** Honest tempo uncertainty tier ("unknown", "provisional", "confident"). */
  QString tempoUncertainty() const { return tempo_uncertainty_; }
signals:
  /** Emitted on the owning thread when a newer update is applied. */
  void changed();
private:
  beatglass::PresentationGate gate_;
  QString status_ = QStringLiteral("Stopped");
  QString tempo_ = QStringLiteral("\u2014");
  QString key_ = QStringLiteral("\u2014");
  QString short_key_ = QStringLiteral("\u2014");
  QString camelot_;
  QString alternative_key_;
  QString alternative_camelot_;
  QString chord_ = QStringLiteral("\u2014");
  QVariantList recent_chords_;
  double beat_phase_{0.0};
  double signal_level_{0.0};
  QString harmony_uncertainty_ = QStringLiteral("unknown");
  QString tempo_uncertainty_ = QStringLiteral("unknown");
};
