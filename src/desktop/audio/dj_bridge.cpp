#include "audio/dj_bridge.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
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
  connect(&timer_, &QTimer::timeout, this, &DjBridge::drain);
  timer_.start(40);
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
    ++request_generation_;
  }
  wake_.notify_one();
  emit stateChanged();
}

void DjBridge::selectEndpoint(const QString& id) {
  if (id.isEmpty()) return;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_endpoint_ = id.toStdString();
    selected_endpoint_ = id;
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

void DjBridge::drain() {
  std::optional<PresentationUpdate> update;
  std::optional<std::string> next_status;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    update = std::move(pending_);
    pending_.reset();
    if (have_status_) {
      next_status = std::move(pending_status_);
      have_status_ = false;
    }
  }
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

  LiveTempoPipeline pipeline("desktop-live-tempo-experimental");
  std::string requested_id;
  std::string active_id;
  std::string active_persistent_name;
  std::uint32_t active_rate = 48000;
  std::uint32_t active_channels = 2;
  bool streaming = false;
  auto next_probe = std::chrono::steady_clock::time_point{};

  auto publish_update = [&](std::uint64_t generation, bool still_requested) {
    if (auto update = pipeline.take_update()) {
      std::lock_guard<std::mutex> lock(mutex_);
      if (!update->snapshot || (still_requested && generation == request_generation_)) {
        pending_ = std::move(update);
      }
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
    std::optional<std::string> endpoint_change;
    std::uint64_t generation = 0;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait_for(lock, std::chrono::milliseconds(40));
      requested = requested_;
      quitting = quitting_;
      reset = reset_pending_;
      reset_pending_ = false;
      generation = request_generation_;
      endpoint_change = std::move(pending_endpoint_);
    }
    if (quitting) break;

    if (endpoint_change) {
      requested_id = std::move(*endpoint_change);
      active_persistent_name.clear();
      reset = true;
    }

    if (reset || !requested) {
      if (streaming || !active_id.empty()) stop_stream(generation);
      if (!requested) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (generation == request_generation_) {
          pending_status_ = "Stopped";
          have_status_ = true;
        }
        continue;
      }
      next_probe = {};
    }

    std::string status_text = "Starting";
    const auto now = std::chrono::steady_clock::now();
    const auto now_ns = LiveTempoPipeline<>::now_ns();

    if (!backend) {
      status_text = "Capture backend unavailable";
    } else {
      if (streaming) {
        const auto st = backend->poll_status();
        if (st.requires_reacquisition()) {
          stop_stream(generation);
          status_text = "Reacquiring";
          next_probe = now + std::chrono::milliseconds(500);
        } else {
          beatglass::platform::CapturedPcmBlock block{};
          for (unsigned i = 0; i < 16 && backend->pop(block); ++i) {
            LiveCaptureChunk chunk;
            chunk.epoch = block.epoch;
            chunk.first_frame = block.first_frame;
            chunk.host_time_ns = block.host_time_ns;
            chunk.host_time_valid = block.host_time_valid;
            chunk.sample_rate = block.sample_rate;
            chunk.channels = block.channels;
            chunk.discontinuity = block.discontinuity;
            chunk.samples = std::span<const float>(block.samples, block.sample_count);
            if (!pipeline.ingest(chunk, now_ns)) {
              stop_stream(generation);
              status_text = "Error";
              next_probe = now + std::chrono::seconds(1);
              break;
            }
          }
          if (streaming) {
            pipeline.check_staleness(now_ns);
            publish_update(generation, true);
            status_text = "Monitoring";
          }
        }
      }

      if (!streaming && now >= next_probe) {
        next_probe = now + std::chrono::seconds(1);
        const auto snap = discovery();
        if (!snap.error.empty()) {
          status_text = "Error: " + snap.error;
        } else if (snap.endpoints.empty()) {
          status_text = "Waiting for output device";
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
            status_text = "Reacquiring";
          } else {
            const auto epoch = epochs_.next();
            if (!epoch) {
              status_text = "Capture epoch exhausted";
            } else {
              active_rate = target->sample_rate ? target->sample_rate : 48000;
              active_channels = target->channels ? target->channels : 2;
              if (backend->start(target->id, *epoch, active_rate, active_channels)) {
                streaming = true;
                active_id = target->id;
                active_persistent_name = target->persistent_name;
                status_text = "Monitoring";
              } else {
                status_text = "Error";
              }
            }
          }
        }
      }
    }

    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (generation == request_generation_) {
        pending_status_ = std::move(status_text);
        have_status_ = true;
      }
    }
  }

  stop_stream(request_generation_);
}
} // namespace beatglass::desktop
