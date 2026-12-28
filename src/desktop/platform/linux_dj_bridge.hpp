#pragma once
#pragma push_macro("slots")
#undef slots
#include "beatglass/capture/pipewire_source.hpp"
#include "beatglass/capture/source_lifecycle.hpp"
#include "beatglass/core/presentation_gate.hpp"
#pragma pop_macro("slots")
#include <QObject>
#include <QString>
#include <QTimer>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

Q_DECLARE_METATYPE(beatglass::PresentationUpdate)

namespace beatglass::linux_platform {
/** GUI-thread bridge driving PipeWire sink-monitor capture and live aubio tempo analysis
 * on an owned worker thread. Publishes revisioned `PresentationUpdate` snapshots and clears
 * onto the GUI thread; no audio callback ever touches UI state. */
class DjBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool active READ active NOTIFY stateChanged)
  Q_PROPERTY(QString status READ status NOTIFY stateChanged)
  Q_PROPERTY(QString selectedEndpoint READ selectedEndpoint NOTIFY stateChanged)
public:
  using BackendFactory = std::function<std::unique_ptr<beatglass::pipewire::MonitorBackend>()>;
  using DiscoveryFn = std::function<beatglass::pipewire::Discovery()>;

  /** Construct on the GUI thread, borrowing the process-wide `SourceEpochAllocator`.
   * Optional backend/discovery factories serve as deterministic test seams. */
  explicit DjBridge(SourceEpochAllocator& epochs, QObject* parent = nullptr,
                    BackendFactory backend_factory = {}, DiscoveryFn discovery = {});
  ~DjBridge() override;

  /** Request live PipeWire output monitoring asynchronously on the worker thread. */
  Q_INVOKABLE void start();
  /** Stop monitoring and deliver a revisioned clear asynchronously. */
  Q_INVOKABLE void stop();
  /** Select an explicit sink serial; triggers clean reacquisition with a fresh epoch if active. */
  Q_INVOKABLE void selectEndpoint(const QString& id);

  bool active() const;
  QString status() const;
  QString selectedEndpoint() const;

signals:
  /** Emitted on the GUI thread with a revisioned snapshot or clear. */
  void presentationUpdate(beatglass::PresentationUpdate update);
  /** Emitted on the GUI thread when active state, status, or selected endpoint changes. */
  void stateChanged();

private:
  void run(BackendFactory backend_factory, DiscoveryFn discovery);
  void drain();

  SourceEpochAllocator& epochs_;
  mutable std::mutex mutex_;
  std::condition_variable wake_;
  bool requested_{false};
  bool quitting_{false};
  bool reset_pending_{false};
  std::optional<std::string> pending_endpoint_;
  QString selected_endpoint_;
  std::uint64_t request_generation_{0};
  std::optional<PresentationUpdate> pending_;
  std::string pending_status_;
  bool have_status_{false};
  QString status_{QStringLiteral("Stopped")};
  QTimer timer_;
  std::thread worker_;
};
} // namespace beatglass::linux_platform
