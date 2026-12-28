#pragma once
#include "beatglass/capture/source_lifecycle.hpp"
#include <QObject>
#include <QString>
/** GUI-thread owner for capture lifecycle status; no audio work occurs here. */
class CaptureMonitorBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString status READ status NOTIFY changed)

 public:
  explicit CaptureMonitorBridge(QObject* parent = nullptr) : QObject(parent) {}
  QString status() const;
  Q_INVOKABLE bool start();
  Q_INVOKABLE void stop();
  /** Synchronize status text from an attached native capture bridge on the GUI thread. */
  void syncStatus(const QString& status);

 signals:
  void changed();
  /** Emitted when the user requests capture monitoring start. */
  void startRequested();
  /** Emitted when the user requests capture monitoring stop. */
  void stopRequested();

 private:
  beatglass::SourceLifecycle lifecycle_;
  QString external_status_;
};
