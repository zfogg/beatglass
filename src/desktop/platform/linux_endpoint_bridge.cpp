#include "linux_endpoint_bridge.hpp"
#include <QMetaObject>
#include <QPointer>
#include <QVariantMap>
#include <chrono>
#include <utility>

namespace beatglass::linux_platform {
EndpointBridge::EndpointBridge(QObject* parent, DiscoveryFn discovery)
    : QObject(parent),
      discovery_(discovery
                     ? std::move(discovery)
                     : DiscoveryFn{[] {
                         return beatglass::pipewire::discover_sinks(std::chrono::milliseconds(500));
                       }}) {}

EndpointBridge::~EndpointBridge() { stopWatching(); }

void EndpointBridge::updateStatus() {
  if (!error_.isEmpty()) {
    status_ = QStringLiteral("Error: ") + error_;
  } else if (selection_lost_) {
    status_ = QStringLiteral("Selection lost");
  } else if (endpoints_.isEmpty()) {
    status_ = QStringLiteral("Empty");
  } else {
    status_ = QStringLiteral("Ready");
  }
}

void EndpointBridge::refresh() {
  refresh_pending_ = false;
  const auto previous = selected_;
  const auto previous_name = selected_node_name_;
  snapshot_ = discovery_ ? discovery_() : beatglass::pipewire::Discovery{};
  endpoints_.clear();
  error_ = QString::fromStdString(snapshot_.error);

  if (snapshot_.error.empty()) {
    for (const auto& sink : snapshot_.sinks) {
      endpoints_.append(QVariantMap{
          {QStringLiteral("id"), QString::fromStdString(sink.serial)},
          {QStringLiteral("name"), QString::fromStdString(sink.description.empty() ? sink.name : sink.description)},
          {QStringLiteral("nodeName"), QString::fromStdString(sink.name)},
          {QStringLiteral("default"), sink.is_default},
          {QStringLiteral("sampleRate"), static_cast<int>(sink.sample_rate)},
          {QStringLiteral("channels"), static_cast<int>(sink.channels)},
      });
    }

    if (!previous.isEmpty()) {
      const auto* match = beatglass::pipewire::find_reidentified_sink(
          snapshot_.sinks, previous.toStdString(), previous_name);
      if (match) {
        selected_ = QString::fromStdString(match->serial);
        selected_node_name_ = match->name;
        selected_rate_ = match->sample_rate;
        selected_channels_ = match->channels;
        selection_lost_ = false;
      } else {
        selected_.clear();
        selected_node_name_.clear();
        selection_lost_ = true;
      }
    } else {
      selection_lost_ = false;
      const beatglass::pipewire::Sink* chosen = nullptr;
      for (const auto& sink : snapshot_.sinks) {
        if (sink.is_default) {
          chosen = &sink;
          break;
        }
      }
      if (!chosen && !snapshot_.sinks.empty()) {
        chosen = &snapshot_.sinks.front();
      }
      if (chosen) {
        selected_ = QString::fromStdString(chosen->serial);
        selected_node_name_ = chosen->name;
        selected_rate_ = chosen->sample_rate;
        selected_channels_ = chosen->channels;
      }
    }
  } else {
    selected_.clear();
    selected_node_name_.clear();
    selection_lost_ = !previous.isEmpty();
  }
  updateStatus();
  emit changed();
}

bool EndpointBridge::select(const QString& id) {
  if (id.isEmpty() || !snapshot_.error.empty()) return false;
  const std::string target = id.toStdString();
  const beatglass::pipewire::Sink* found = nullptr;
  for (const auto& sink : snapshot_.sinks) {
    if (sink.serial == target) {
      found = &sink;
      break;
    }
  }
  if (!found) return false;
  selected_ = QString::fromStdString(found->serial);
  selected_node_name_ = found->name;
  selected_rate_ = found->sample_rate;
  selected_channels_ = found->channels;
  selection_lost_ = false;
  updateStatus();
  emit changed();
  return true;
}

bool EndpointBridge::startWatching() {
  if (!watcher_) {
    watcher_ = std::make_unique<beatglass::pipewire::RegistryWatcher>();
  }
  if (watcher_->running()) return true;
  QPointer<EndpointBridge> self(this);
  return watcher_->start([self] {
    if (!self) return;
    QMetaObject::invokeMethod(
        self.data(),
        [self] {
          if (!self || self->refresh_pending_) return;
          self->refresh_pending_ = true;
          QMetaObject::invokeMethod(self.data(), &EndpointBridge::refresh, Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
  });
}

void EndpointBridge::stopWatching() noexcept {
  if (watcher_) watcher_->stop();
}
} // namespace beatglass::linux_platform
