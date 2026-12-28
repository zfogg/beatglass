#include "capture_monitor_bridge.hpp"

QString CaptureMonitorBridge::status() const {
  if (!external_status_.isEmpty()) return external_status_;
  switch (lifecycle_.state()) {
    case beatglass::SourceState::starting: return QStringLiteral("Starting");
    case beatglass::SourceState::running: return QStringLiteral("Monitoring");
    case beatglass::SourceState::interrupted: return QStringLiteral("Reacquiring");
    case beatglass::SourceState::error: return QStringLiteral("Error");
    default: return QStringLiteral("Stopped");
  }
}

bool CaptureMonitorBridge::start() {
  const bool ok = lifecycle_.start().has_value();
  if (ok) {
    external_status_.clear();
    emit startRequested();
    emit changed();
  }
  return ok;
}

void CaptureMonitorBridge::stop() {
  lifecycle_.stop();
  external_status_.clear();
  emit stopRequested();
  emit changed();
}

void CaptureMonitorBridge::syncStatus(const QString& next) {
  if (external_status_ == next) return;
  external_status_ = next;
  emit changed();
}
