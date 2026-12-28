#include "playback_session_bridge.hpp"
#include "beatglass/core/telemetry.hpp"
#include "platform/audio_backends.hpp"

QString PlaybackSessionBridge::state() const {
  switch (session_.state()) {
    case beatglass::PlaybackState::playing: return QStringLiteral("Playing");
    case beatglass::PlaybackState::paused: return QStringLiteral("Paused");
    default: return QStringLiteral("Stopped");
  }
}

void PlaybackSessionBridge::setDeviceId(int id) noexcept {
  if (device_id_ == id) return;
  device_id_ = id;
  if (native_running_ && native_) {
    native_->stop();
    native_running_ = false;
    native_error_ = QStringLiteral("Output device changed; restart native playback");
  }
  emit changed();
}

bool PlaybackSessionBridge::open(qulonglong epoch) {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::playback_command);
  span.set_attribute("beatglass.playback.action", "open");
  span.set_attribute("beatglass.playback.epoch", static_cast<std::int64_t>(epoch));
  const bool ok = session_.start(epoch);
  if (!ok) beatglass::telemetry::record_metric(beatglass::telemetry::MetricId::playback_underruns, 1.0);
  if (ok) { emit epochChanged(); emit stateChanged(); emit changed(); }
  return ok;
}

bool PlaybackSessionBridge::openSource(const QUrl& source, qulonglong epoch) {
  if (!source.isValid() || source.isEmpty()) return false;
  const bool ok = session_.start(epoch);
  if (ok) { source_ = source; emit sourceChanged(); emit epochChanged(); emit stateChanged(); emit changed(); }
  return ok;
}

bool PlaybackSessionBridge::replaceSource(const QUrl& source, qulonglong epoch) {
  if (!source.isValid() || source.isEmpty() || !session_.replace(epoch)) return false;
  if (native_) {
    native_->stop();
    native_running_ = false;
  }
  source_ = source;
  emit sourceChanged();
  emit epochChanged();
  emit stateChanged();
  emit changed();
  return true;
}

bool PlaybackSessionBridge::pause() {
  const bool ok = session_.pause();
  if (!ok) return false;
  if (native_running_ && native_ && !native_->pause()) {
    (void)session_.resume();
    return false;
  }
  emit stateChanged();
  emit changed();
  return true;
}

void PlaybackSessionBridge::stop() {
  session_.stop();
  if (native_) native_->stop();
  native_running_ = false;
  native_error_.clear();
  source_ = QUrl{}; emit sourceChanged(); emit epochChanged(); emit stateChanged(); emit changed();
}

bool PlaybackSessionBridge::seek(qulonglong frame, qulonglong epoch) {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::playback_command);
  span.set_attribute("beatglass.playback.action", "seek");
  span.set_attribute("beatglass.playback.frame", static_cast<std::int64_t>(frame));
  span.set_attribute("beatglass.playback.epoch", static_cast<std::int64_t>(epoch));
  const bool had_native = native_running_ && native_ && native_rate_ > 0 && native_channels_ > 0 && native_max_samples_ > 0;
  const bool ok = session_.seek(frame, epoch);
  if (!ok) beatglass::telemetry::record_metric(beatglass::telemetry::MetricId::playback_underruns, 1.0);
  if (ok && native_) {
    native_->stop();
    native_running_ = false;
    if (had_native) {
      std::string error;
      const bool restarted = device_id_ >= 0
          ? native_->start_device(device_id_, static_cast<std::uint32_t>(native_rate_),
                                  static_cast<std::uint16_t>(native_channels_),
                                  static_cast<std::size_t>(native_max_samples_), epoch, error)
          : native_->start(static_cast<std::uint32_t>(native_rate_),
                           static_cast<std::uint16_t>(native_channels_),
                           static_cast<std::size_t>(native_max_samples_), epoch, error);
      native_epoch_ = epoch;
      native_running_ = restarted;
      native_error_ = restarted ? QString{} : QString::fromStdString(error);
    }
  }
  if (ok) { emit epochChanged(); emit stateChanged(); emit changed(); }
  return ok;
}

void PlaybackSessionBridge::refreshDevices() {
  devices_.clear();
  bool selected_present = device_id_ < 0;
  for (const auto& device : beatglass::platform::enumerate_playback_devices()) {
    if (device.id == device_id_) selected_present = true;
    const QString label = device.backend_label.empty()
        ? QString::fromStdString(device.name)
        : QStringLiteral("[") + QString::fromStdString(device.backend_label) + QStringLiteral("] ") +
              QString::fromStdString(device.name);
    devices_.append(QString::number(device.id) + QStringLiteral(": ") + label);
  }
  if (!selected_present && native_running_) {
    if (native_) native_->stop();
    native_running_ = false;
    native_error_ = QStringLiteral("Selected output disappeared; choose another device and restart");
  }
  emit changed();
}

bool PlaybackSessionBridge::startNative(qulonglong epoch, int sampleRate, int channels, int maxSamples) {
  native_epoch_ = epoch;
  native_rate_ = sampleRate;
  native_channels_ = channels;
  native_max_samples_ = maxSamples;
  if (sampleRate <= 0 || channels <= 0 || maxSamples <= 0) {
    native_error_ = QStringLiteral("Invalid native playback format");
    emit changed();
    return false;
  }
  if (!native_) native_ = std::make_unique<beatglass::desktop::PlatformPlaybackSession>();
  std::string error;
  const bool ok = device_id_ >= 0
      ? native_->start_device(device_id_, static_cast<std::uint32_t>(sampleRate),
                              static_cast<std::uint16_t>(channels),
                              static_cast<std::size_t>(maxSamples), epoch, error)
      : native_->start(static_cast<std::uint32_t>(sampleRate),
                       static_cast<std::uint16_t>(channels),
                       static_cast<std::size_t>(maxSamples), epoch, error);
  if (ok) {
    native_running_ = true;
    native_error_.clear();
  } else {
    native_running_ = false;
    native_error_ = QString::fromStdString(error);
  }
  emit changed();
  return ok;
}

bool PlaybackSessionBridge::retryNative() {
  if (!native_epoch_ || native_rate_ <= 0 || native_channels_ <= 0 || native_max_samples_ <= 0) {
    return false;
  }
  return startNative(native_epoch_, native_rate_, native_channels_, native_max_samples_);
}

bool PlaybackSessionBridge::resume() {
  const bool ok = session_.resume();
  if (!ok) return false;
  if (native_running_ && native_ && !native_->resume()) {
    (void)session_.pause();
    return false;
  }
  emit stateChanged();
  emit changed();
  return true;
}
