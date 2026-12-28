#pragma once
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include <QObject>
#include <QString>
#include <QVariantList>
#include <functional>
#include <memory>

namespace beatglass::linux_platform {
/** GUI-thread PipeWire output-sink snapshot bridge with live hotplug refresh and
 * re-identification across server restarts. No audio callback runs on this thread. */
class EndpointBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantList endpoints READ endpoints NOTIFY changed)
  Q_PROPERTY(QString selectedEndpoint READ selectedEndpoint NOTIFY changed)
  Q_PROPERTY(bool selectionLost READ selectionLost NOTIFY changed)
  Q_PROPERTY(QString error READ error NOTIFY changed)
  Q_PROPERTY(QString status READ status NOTIFY changed)
public:
  using DiscoveryFn = std::function<beatglass::pipewire::Discovery()>;

  /** Construct on the GUI thread. An optional discovery function acts as a synchronous test seam. */
  explicit EndpointBridge(QObject* parent = nullptr, DiscoveryFn discovery = {});
  ~EndpointBridge() override;

  /** Refresh the owned PipeWire sink snapshot on the GUI/control thread. */
  Q_INVOKABLE void refresh();
  /** Select a sink serial from the current snapshot; stale or unknown serials are rejected. */
  Q_INVOKABLE bool select(const QString& id);
  /** Start watching live PipeWire registry changes and coalesce refreshes onto the GUI thread. */
  bool startWatching();
  /** Stop the background PipeWire registry watcher. */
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
  void updateStatus();

  DiscoveryFn discovery_;
  beatglass::pipewire::Discovery snapshot_;
  std::unique_ptr<beatglass::pipewire::RegistryWatcher> watcher_;
  QVariantList endpoints_;
  QString selected_;
  std::string selected_node_name_;
  std::uint32_t selected_rate_{48000};
  std::uint32_t selected_channels_{2};
  bool selection_lost_{false};
  bool refresh_pending_{false};
  QString error_;
  QString status_{QStringLiteral("Stopped")};
};
} // namespace beatglass::linux_platform
