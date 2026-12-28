#include "audio/endpoint_bridge.hpp"
#include <QMetaObject>
#include <QVariantMap>
#include <chrono>
#include <utility>

namespace beatglass::desktop {
EndpointBridge::EndpointBridge(QObject* parent,
                               DiscoveryFn discovery,
                               WatcherFactory watcher_factory)
    : QObject(parent),
      discovery_(discovery
                     ? std::move(discovery)
                     : DiscoveryFn{[] {
                         return beatglass::platform::discover_endpoints(std::chrono::milliseconds(500));
                       }}),
      watcher_factory_(watcher_factory
                           ? std::move(watcher_factory)
                           : WatcherFactory{[] {
                               return beatglass::platform::make_endpoint_watcher();
                             }}) {}

EndpointBridge::~EndpointBridge() {
  if (watch_state_) watch_state_->alive.store(false, std::memory_order_release);
  stopWatching();
}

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
  const auto previous = selected_;
  const auto previous_persistent = selected_persistent_name_;
  snapshot_ = discovery_ ? discovery_() : beatglass::platform::EndpointSnapshot{};
  endpoints_.clear();
  error_ = QString::fromStdString(snapshot_.error);

  if (snapshot_.error.empty()) {
    for (const auto& ep : snapshot_.endpoints) {
      endpoints_.append(QVariantMap{
          {QStringLiteral("id"), QString::fromStdString(ep.id)},
          {QStringLiteral("name"), QString::fromStdString(ep.name.empty() ? ep.persistent_name : ep.name)},
          {QStringLiteral("nodeName"), QString::fromStdString(ep.persistent_name)},
          {QStringLiteral("default"), ep.is_default},
          {QStringLiteral("sampleRate"), static_cast<int>(ep.sample_rate)},
          {QStringLiteral("channels"), static_cast<int>(ep.channels)},
      });
    }

    if (!previous.isEmpty()) {
      const auto* match = beatglass::platform::find_reidentified_endpoint(
          snapshot_.endpoints, previous.toStdString(), previous_persistent);
      if (match) {
        selected_ = QString::fromStdString(match->id);
        selected_persistent_name_ = match->persistent_name;
        selected_rate_ = match->sample_rate;
        selected_channels_ = match->channels;
        selection_lost_ = false;
      } else {
        selected_.clear();
        selected_persistent_name_.clear();
        selection_lost_ = true;
      }
    } else {
      selection_lost_ = false;
      const beatglass::platform::EndpointInfo* chosen = nullptr;
      for (const auto& ep : snapshot_.endpoints) {
        if (ep.is_default) {
          chosen = &ep;
          break;
        }
      }
      if (!chosen && !snapshot_.endpoints.empty()) {
        chosen = &snapshot_.endpoints.front();
      }
      if (chosen) {
        selected_ = QString::fromStdString(chosen->id);
        selected_persistent_name_ = chosen->persistent_name;
        selected_rate_ = chosen->sample_rate;
        selected_channels_ = chosen->channels;
      }
    }
  } else {
    selected_.clear();
    selected_persistent_name_.clear();
    selection_lost_ = !previous.isEmpty();
  }
  updateStatus();
  emit changed();
}

bool EndpointBridge::select(const QString& id) {
  if (id.isEmpty() || !snapshot_.error.empty()) return false;
  const std::string target = id.toStdString();
  const beatglass::platform::EndpointInfo* found = nullptr;
  for (const auto& ep : snapshot_.endpoints) {
    if (ep.id == target) {
      found = &ep;
      break;
    }
  }
  if (!found) return false;
  selected_ = QString::fromStdString(found->id);
  selected_persistent_name_ = found->persistent_name;
  selected_rate_ = found->sample_rate;
  selected_channels_ = found->channels;
  selection_lost_ = false;
  updateStatus();
  emit changed();
  return true;
}

bool EndpointBridge::startWatching() {
  if (!watcher_ && watcher_factory_) {
    watcher_ = watcher_factory_();
  }
  if (!watcher_) return false;
  if (watcher_->running()) return true;
  auto state = watch_state_;
  auto* target = this;
  return watcher_->start([state, target] {
    if (!state->alive.load(std::memory_order_acquire)) return;
    bool expected = false;
    if (!state->refresh_queued.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
      return;
    }
    QMetaObject::invokeMethod(
        target,
        [state, target] {
          state->refresh_queued.store(false, std::memory_order_release);
          if (!state->alive.load(std::memory_order_acquire)) return;
          target->refresh();
        },
        Qt::QueuedConnection);
  });
}

void EndpointBridge::stopWatching() noexcept {
  if (watcher_) watcher_->stop();
}
} // namespace beatglass::desktop
