#pragma once
#include "audio/playback_session.hpp"
#include "beatglass/core/playback_session.hpp"
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <memory>
#include <mutex>
#include <thread>

/** GUI-thread control bridge for the core playback seek/session contract.
 * Wires ``beatglass::FileReader`` into an epoch-scoped background playback worker that
 * decodes PCM and feeds the link-time OS playback backend selected by CMake under
 * ``src/desktop/platform/`` (or an injected test ``DriverFactory``). */
class PlaybackSessionBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString state READ state NOTIFY stateChanged)
  Q_PROPERTY(qulonglong epoch READ epoch NOTIFY epochChanged)
  Q_PROPERTY(qulonglong currentFrame READ currentFrame NOTIFY changed)
  Q_PROPERTY(QUrl source READ source NOTIFY sourceChanged)
  Q_PROPERTY(QStringList devices READ devices NOTIFY changed)
  Q_PROPERTY(int deviceId READ deviceId WRITE setDeviceId NOTIFY changed)
  Q_PROPERTY(bool nativeRunning READ nativeRunning NOTIFY changed)
  Q_PROPERTY(QString nativeError READ nativeError NOTIFY changed)
public:
  explicit PlaybackSessionBridge(
      QObject* parent = nullptr,
      beatglass::desktop::PlatformPlaybackSession::DriverFactory driver_factory = {});
  ~PlaybackSessionBridge() override;
  QString state() const;
  qulonglong epoch() const noexcept { return session_.epoch(); }
  qulonglong currentFrame() const noexcept { return session_.next_frame(); }
  QUrl source() const { return source_; }
  QStringList devices() const { return devices_; }
  int deviceId() const noexcept { return device_id_; }
  void setDeviceId(int id) noexcept;
  Q_INVOKABLE void refreshDevices();
  /** Start native playback with decoded source format (derived from FileReader when a local source is open) and selected device. */
  Q_INVOKABLE bool startNative(qulonglong epoch, int sampleRate, int channels, int maxSamples);
  /** Retry the last failed native start using the same format/device. */
  Q_INVOKABLE bool retryNative();
  bool nativeRunning() const noexcept { return native_running_; }
  QString nativeError() const { return native_error_; }
  /** Active native stream sample rate in Hz (reflects decoded FileReader metadata when active). */
  int nativeSampleRate() const noexcept { return native_rate_; }
  /** Active native stream channel count (reflects decoded FileReader metadata when active). */
  int nativeChannels() const noexcept { return native_channels_; }
  Q_INVOKABLE bool open(qulonglong epoch);
  Q_INVOKABLE bool openSource(const QUrl& source, qulonglong epoch);
  Q_INVOKABLE bool replaceSource(const QUrl& source, qulonglong epoch);
  Q_INVOKABLE bool pause();
  Q_INVOKABLE bool resume();
  Q_INVOKABLE void stop();
  Q_INVOKABLE bool seek(qulonglong frame, qulonglong epoch);
signals:
  void changed();
  /** Emitted when playback state changes so QML can clear stale visualization selection. */
  void stateChanged();
  /** Emitted when playback epoch changes so QML can invalidate accepted snapshots. */
  void epochChanged();
  /** Emitted when the playback source changes so QML can invalidate accepted snapshots. */
  void sourceChanged();
private:
  struct WorkerState;
  void stopNativeWorker() noexcept;
  bool startNativeForCurrentSource(qulonglong epoch, qulonglong startFrame,
                                   int fallbackRate, int fallbackChannels, int maxSamples);
  void publishWorkerFrame(qulonglong nativeEpoch, qulonglong renderedEndFrame);
  void publishWorkerError(qulonglong nativeEpoch, const QString& error);

  beatglass::desktop::PlatformPlaybackSession::DriverFactory driver_factory_;
  beatglass::PlaybackSession session_;
  QUrl source_;
  QStringList devices_;
  int device_id_{-1};
  bool native_running_{};
  QString native_error_;
  qulonglong native_epoch_{};
  int native_rate_{}, native_channels_{}, native_max_samples_{};
  std::unique_ptr<beatglass::desktop::PlatformPlaybackSession> native_;
  std::shared_ptr<WorkerState> worker_state_;
  std::jthread worker_;
  std::mutex native_io_mutex_;
  QPointer<PlaybackSessionBridge> weak_self_{this};
};
