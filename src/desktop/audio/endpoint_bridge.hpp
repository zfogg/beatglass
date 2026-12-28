#pragma once
#include "platform/audio_backends.hpp"
#include <QObject>
#include <QString>
#include <QVariantList>
#include <atomic>
#include <functional>
#include <memory>

namespace beatglass::desktop {
/** Shared GUI-thread output-endpoint snapshot bridge across all platforms.
 * Delegates OS discovery and hotplug watching to ``beatglass::platform`` factories
 * compiled for the target OS by CMake; no audio callbacks run on this thread. */
class EndpointBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantList endpoints READ endpoints NOTIFY changed)
  Q_PROPERTY(QString selectedEndpoint READ selectedEndpoint NOTIFY changed)
  Q_PROPERTY(bool selectionLost READ selectionLost NOTIFY changed)
  Q_PROPERTY(QString error READ error NOTIFY changed)
  Q_PROPERTY(QString status READ status NOTIFY changed)
public:
  using DiscoveryFn = std::function<beatglass::platform::EndpointSnapshot()>;
  using WatcherFactory = std::function<std::unique_ptr<beatglass::platform::EndpointWatcher>()>;

  /** Construct on the GUI thread; optional factories act as synchronous unit-test seams. */
  explicit EndpointBridge(QObject* parent = nullptr,
                          DiscoveryFn discovery = {},
                          WatcherFactory watcher_factory = {});
  ~EndpointBridge() override;

  /** Refresh the owned output-endpoint snapshot on the GUI/control thread. */
  Q_INVOKABLE void refresh();
  /** Select an endpoint ID from the current snapshot; unknown or stale IDs are rejected. */
  Q_INVOKABLE bool select(const QString& id);
  /** Start watching live OS endpoint changes and coalesce refreshes onto the GUI thread. */
  bool startWatching();
  /** Stop the background OS endpoint watcher; safe to call repeatedly. */
  void stopWatching() noexcept;

  QVariantList endpoints() const { return endpoints_; }
  QString selectedEndpoint() const { return selected_; }
  bool selectionLost() const { return selection_lost_; }
  QString error() const { return error_; }
  QString status() const { return status_; }
  std::uint32_t selectedSampleRate() const noexcept { return selected_rate_; }
  std::uint32_t selectedChannels() const noexcept { return selected_channels_; }

signals:
  void changed();

private:
  struct WatchState {
    std::atomic<bool> alive{true};
    std::atomic<bool> refresh_queued{false};
  };

  void updateStatus();

  DiscoveryFn discovery_;
  WatcherFactory watcher_factory_;
  beatglass::platform::EndpointSnapshot snapshot_;
  std::unique_ptr<beatglass::platform::EndpointWatcher> watcher_;
  std::shared_ptr<WatchState> watch_state_{std::make_shared<WatchState>()};
  QVariantList endpoints_;
  QString selected_;
  std::string selected_persistent_name_;
  std::uint32_t selected_rate_{48000};
  std::uint32_t selected_channels_{2};
  bool selection_lost_{false};
  QString error_;
  QString status_{QStringLiteral("Stopped")};
};
} // namespace beatglass::desktop
