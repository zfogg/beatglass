#include "audio/dj_bridge.hpp"
#include "beatglass/core/musical_intelligence.hpp"
#include <QMetaType>
#include <chrono>
#include <utility>

namespace beatglass::desktop {
DjBridge::DjBridge(SourceEpochAllocator& epochs,
                   QObject* parent,
                   BackendFactory backend_factory,
                   DiscoveryFn discovery)
    : QObject(parent), epochs_(epochs) {
  qRegisterMetaType<PresentationUpdate>();
  qRegisterMetaType<VisualizationFrame>();
  connect(&timer_, &QTimer::timeout, this, &DjBridge::drain);
  timer_.start(33);
  worker_ = std::thread(&DjBridge::run, this, std::move(backend_factory), std::move(discovery));
}

DjBridge::~DjBridge() {
  timer_.stop();
  {
    std::lock_guard<std::mutex> lock(mutex_);
    quitting_ = true;
  }
  wake_.notify_one();
  if (worker_.joinable()) worker_.join();
}

void DjBridge::start() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (requested_) return;
    requested_ = true;
    ++request_generation_;
    have_status_ = false;
  }
  status_ = QStringLiteral("Starting");
  wake_.notify_one();
  emit stateChanged();
}

void DjBridge::stop() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    requested_ = false;
    reset_pending_ = true;
    have_status_ = false;
    if (pending_ && pending_->snapshot) pending_.reset();
    pending_vis_.reset();
    pending_vis_clear_ = true;
    ++request_generation_;
  }
  status_ = QStringLiteral("Stopped");
  wake_.notify_one();
  emit stateChanged();
}

void DjBridge::selectEndpoint(const QString& id) {
  if (id.isEmpty()) return;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (selected_endpoint_ == id) return;
    pending_endpoint_ = id.toStdString();
    selected_endpoint_ = id;
    reset_pending_ = true;
  }
  wake_.notify_one();
  emit stateChanged();
}

void DjBridge::setTempoMultiplier(double factor) {
  const float normalized = factor <= 0.65 ? 0.5f : (factor >= 1.5 ? 2.0f : 1.0f);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (tempo_multiplier_ == normalized) return;
    tempo_multiplier_ = normalized;
    multiplier_dirty_ = true;
  }
  wake_.notify_one();
  emit stateChanged();
}

void DjBridge::resetReacquire() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    tempo_multiplier_ = 1.0f;
    multiplier_dirty_ = true;
    reset_pending_ = true;
  }
  wake_.notify_one();
  emit stateChanged();
}

bool DjBridge::active() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return requested_;
}

QString DjBridge::status() const { return status_; }

QString DjBridge::selectedEndpoint() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return selected_endpoint_;
}

double DjBridge::tempoMultiplier() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return static_cast<double>(tempo_multiplier_);
}

void DjBridge::drain() {
  std::optional<PresentationUpdate> update;
  std::optional<VisualizationFrame> vis_frame;
  bool vis_clear = false;
  std::optional<std::string> next_status;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    update = std::move(pending_);
    pending_.reset();
    vis_frame = std::move(pending_vis_);
    pending_vis_.reset();
    vis_clear = pending_vis_clear_;
    pending_vis_clear_ = false;
    if (have_status_) {
      next_status = std::move(pending_status_);
      have_status_ = false;
    }
  }
  if (vis_clear) emit visualizationCleared();
  if (vis_frame) emit visualizationUpdate(std::move(*vis_frame));
  if (update) emit presentationUpdate(std::move(*update));
  if (next_status) {
    auto q = QString::fromStdString(*next_status);
    if (q != status_) {
      status_ = std::move(q);
      emit stateChanged();
    }
  }
}

void DjBridge::run(BackendFactory backend_factory, DiscoveryFn discovery) {
  auto backend = backend_factory ? backend_factory() : beatglass::platform::make_capture_backend();
  if (!discovery) {
    discovery = [&backend] {
      return backend ? backend->enumerate(std::chrono::milliseconds(500))
                     : beatglass::platform::discover_endpoints(std::chrono::milliseconds(500));
    };
  }

  LiveMusicalPipeline pipeline("desktop-live-musical-intelligence");
  std::string requested_id;
  std::string active_id;
  std::string active_persistent_name;
  std::uint32_t active_rate = 48000;
  std::uint32_t active_channels = 2;
  bool streaming = false;
  auto next_probe = std::chrono::steady_clock::time_point{};
  std::string current_status = "Stopped";
  std::string last_published_status;
  std::uint64_t last_published_generation = 0;

  auto publish_update = [&](std::uint64_t generation, bool still_requested) {
    auto update = pipeline.take_update();
    auto vis = pipeline.take_visualization();
    const bool vis_cleared = pipeline.consume_visualization_cleared();
    if (!update && !vis && !vis_cleared) return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (update && (!update->snapshot || (still_requested && generation == request_generation_))) {
      pending_ = std::move(update);
    }
    if (vis_cleared) {
      pending_vis_.reset();
      pending_vis_clear_ = true;
    }
    if (vis && still_requested && generation == request_generation_) {
      pending_vis_ = std::move(vis);
      pending_vis_clear_ = false;
    }
  };

  auto publish_status = [&](std::uint64_t generation, const std::string& next) {
    if (next == last_published_status && generation == last_published_generation) return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation == request_generation_) {
      pending_status_ = next;
      have_status_ = true;
      last_published_status = next;
      last_published_generation = generation;
    }
  };

  auto stop_stream = [&](std::uint64_t generation) {
    if (streaming && backend) backend->stop();
    streaming = false;
    active_id.clear();
    pipeline.publish_clear();
    publish_update(generation, false);
  };

  for (;;) {
    bool requested = false;
    bool quitting = false;
    bool reset = false;
    bool mult_dirty = false;
    float mult = 1.0f;
    std::optional<std::string> endpoint_change;
    std::uint64_t generation = 0;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait_for(lock, std::chrono::milliseconds(33));
      requested = requested_;
      quitting = quitting_;
      reset = reset_pending_;
      reset_pending_ = false;
      mult_dirty = multiplier_dirty_;
      multiplier_dirty_ = false;
      mult = tempo_multiplier_;
      generation = request_generation_;
      endpoint_change = std::move(pending_endpoint_);
      pending_endpoint_.reset();
    }
    if (quitting) break;

    if (mult_dirty) {
      pipeline.set_tempo_multiplier(mult);
    }

    if (endpoint_change) {
      requested_id = std::move(*endpoint_change);
      active_persistent_name.clear();
      reset = true;
    }

    if (reset || !requested) {
      if (streaming || !active_id.empty()) stop_stream(generation);
      if (!requested) {
        current_status = "Stopped";
        publish_status(generation, current_status);
        continue;
      }
      current_status = "Starting";
      next_probe = {};
    }

    const auto now = std::chrono::steady_clock::now();
    const auto now_ns = LiveMusicalPipeline::now_ns();

    if (!backend) {
      current_status = "Capture backend unavailable";
    } else {
      if (streaming) {
        const auto st = backend->poll_status();
        if (st.requires_reacquisition()) {
          stop_stream(generation);
          current_status = "Reacquiring";
          next_probe = now + std::chrono::milliseconds(500);
        } else {
          constexpr unsigned kMaxBlocksPerTick = 256;
          beatglass::platform::CapturedPcmBlock block{};
          for (unsigned i = 0; i < kMaxBlocksPerTick && backend->pop(block); ++i) {
            const auto block_now_ns = LiveMusicalPipeline::now_ns();
            LiveCaptureChunk chunk;
            chunk.epoch = block.epoch;
            chunk.first_frame = block.first_frame;
            chunk.host_time_ns = block.host_time_ns;
            chunk.host_time_valid = block.host_time_valid;
            chunk.sample_rate = block.sample_rate;
            chunk.channels = block.channels;
            chunk.discontinuity = block.discontinuity;
            chunk.samples = std::span<const float>(block.samples, block.sample_count);
            if (!pipeline.ingest(chunk, block_now_ns)) {
              stop_stream(generation);
              current_status = "Error";
              next_probe = now + std::chrono::seconds(1);
              break;
            }
          }
          if (streaming) {
            pipeline.check_staleness(LiveMusicalPipeline::now_ns());
            publish_update(generation, true);
            current_status = "Monitoring";
          }
        }
      }

      if (!streaming && now >= next_probe) {
        next_probe = now + std::chrono::seconds(1);
        const auto snap = discovery();
        if (!snap.error.empty()) {
          current_status = "Error: " + snap.error;
        } else if (snap.endpoints.empty()) {
          current_status = "Waiting for output device";
        } else {
          const beatglass::platform::EndpointInfo* target = nullptr;
          if (!requested_id.empty()) {
            target = beatglass::platform::find_reidentified_endpoint(
                snap.endpoints, requested_id, active_persistent_name);
          } else {
            for (const auto& ep : snap.endpoints) {
              if (ep.is_default) {
                target = &ep;
                break;
              }
            }
            if (!target) target = &snap.endpoints.front();
          }

          if (!target) {
            current_status = "Reacquiring";
          } else {
            const auto epoch = epochs_.next();
            if (!epoch) {
              current_status = "Capture epoch exhausted";
            } else {
              active_rate = target->sample_rate ? target->sample_rate : 48000;
              active_channels = target->channels ? target->channels : 2;
              if (backend->start(target->id, *epoch, active_rate, active_channels)) {
                streaming = true;
                active_id = target->id;
                active_persistent_name = target->persistent_name;
                current_status = "Monitoring";
              } else {
                current_status = "Error";
              }
            }
          }
        }
      }
    }

    publish_status(generation, current_status);
  }

  if (streaming && backend) backend->stop();
}
} // namespace beatglass::desktop
