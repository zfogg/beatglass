#include "playback_session_bridge.hpp"
#include "beatglass/capture/file_reader.hpp"
#include "beatglass/core/telemetry.hpp"
#include "platform/audio_backends.hpp"
#include <QMetaObject>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <limits>
#include <stop_token>
#include <utility>
#include <vector>

struct PlaybackSessionBridge::WorkerState {
  std::mutex mutex;
  std::condition_variable cv;
  std::stop_source stop_source;
  bool paused{false};
  std::atomic<bool> frame_notify_pending{false};
  std::atomic<std::uint64_t> rendered_end_frame{0};
};

PlaybackSessionBridge::PlaybackSessionBridge(
    QObject* parent,
    beatglass::desktop::PlatformPlaybackSession::DriverFactory driver_factory)
    : QObject(parent), driver_factory_(std::move(driver_factory)) {}

PlaybackSessionBridge::~PlaybackSessionBridge() { stopNativeWorker(); }

QString PlaybackSessionBridge::state() const {
  switch (session_.state()) {
    case beatglass::PlaybackState::playing: return QStringLiteral("Playing");
    case beatglass::PlaybackState::paused: return QStringLiteral("Paused");
    default: return QStringLiteral("Stopped");
  }
}

void PlaybackSessionBridge::stopNativeWorker() noexcept {
  if (worker_state_) {
    worker_state_->stop_source.request_stop();
    {
      std::lock_guard<std::mutex> lk(worker_state_->mutex);
      worker_state_->paused = false;
    }
    worker_state_->cv.notify_all();
  }
  if (worker_.joinable()) {
    worker_.join();
  }
  worker_state_.reset();
  {
    std::lock_guard<std::mutex> io_lk(native_io_mutex_);
    if (native_) native_->stop();
  }
  native_running_ = false;
}

void PlaybackSessionBridge::publishWorkerFrame(qulonglong nativeEpoch, qulonglong renderedEndFrame) {
  if (!native_running_ || native_epoch_ != nativeEpoch) return;
  if (session_.state() != beatglass::PlaybackState::playing) return;
  const std::uint64_t current = session_.next_frame();
  if (renderedEndFrame > current) {
    if (session_.accept(session_.epoch(), current, renderedEndFrame - current)) {
      emit changed();
    }
  }
}

void PlaybackSessionBridge::publishWorkerError(qulonglong nativeEpoch, const QString& error) {
  if (native_epoch_ != nativeEpoch) return;
  stopNativeWorker();
  native_error_ = error;
  emit changed();
}

bool PlaybackSessionBridge::startNativeForCurrentSource(
    qulonglong epoch, qulonglong startFrame,
    int fallbackRate, int fallbackChannels, int maxSamples) {
  stopNativeWorker();

  if (epoch == 0 || maxSamples <= 0) {
    native_error_ = QStringLiteral("Invalid native playback format");
    return false;
  }

  const bool has_local_source = !source_.isEmpty() && source_.isLocalFile();
  std::unique_ptr<beatglass::FileReader> reader;
  std::uint32_t actualRate = 0;
  std::uint16_t actualChannels = 0;
  std::size_t chunkSamples = 0;

  if (has_local_source) {
    const std::filesystem::path filePath(source_.toLocalFile().toStdString());
    try {
      if (startFrame == 0) {
        reader = std::make_unique<beatglass::FileReader>(filePath, epoch);
      } else {
        if (epoch < 2) {
          native_error_ = QStringLiteral("Playback seek requires a strictly newer nonzero epoch");
          return false;
        }
        reader = std::make_unique<beatglass::FileReader>(filePath, epoch - 1);
        reader->seek(startFrame, epoch);
      }
    } catch (const std::exception& e) {
      native_error_ = QString::fromUtf8(e.what());
      return false;
    }

    const auto meta = reader->metadata();
    if (meta.sample_rate == 0 || meta.channels == 0 ||
        meta.channels > std::numeric_limits<std::uint16_t>::max()) {
      native_error_ = QStringLiteral("Decoded audio file has invalid playback format");
      return false;
    }
    actualRate = meta.sample_rate;
    actualChannels = static_cast<std::uint16_t>(meta.channels);
    const std::size_t boundedSamples = std::min<std::size_t>(static_cast<std::size_t>(maxSamples), 4096);
    chunkSamples = (boundedSamples / actualChannels) * actualChannels;
    if (chunkSamples == 0) {
      native_error_ = QStringLiteral("Invalid native playback block size for channel count");
      return false;
    }
  } else {
    if (fallbackRate <= 0 || fallbackChannels <= 0 ||
        fallbackChannels > std::numeric_limits<std::uint16_t>::max()) {
      native_error_ = QStringLiteral("Invalid native playback format");
      return false;
    }
    actualRate = static_cast<std::uint32_t>(fallbackRate);
    actualChannels = static_cast<std::uint16_t>(fallbackChannels);
    const std::size_t boundedSamples = std::min<std::size_t>(static_cast<std::size_t>(maxSamples), 4096);
    chunkSamples = (boundedSamples / actualChannels) * actualChannels;
    if (chunkSamples == 0) {
      native_error_ = QStringLiteral("Invalid native playback format");
      return false;
    }
  }

  native_epoch_ = epoch;
  native_rate_ = static_cast<int>(actualRate);
  native_channels_ = static_cast<int>(actualChannels);
  native_max_samples_ = static_cast<int>(chunkSamples);

  std::string error;
  bool started = false;
  {
    std::lock_guard<std::mutex> io_lk(native_io_mutex_);
    if (!native_) {
      native_ = std::make_unique<beatglass::desktop::PlatformPlaybackSession>(driver_factory_);
    }
    started = device_id_ >= 0
        ? native_->start_device(device_id_, actualRate, actualChannels, chunkSamples, epoch, error)
        : native_->start(actualRate, actualChannels, chunkSamples, epoch, error);
  }
  if (!started) {
    native_running_ = false;
    native_error_ = QString::fromStdString(error);
    return false;
  }

  native_running_ = true;
  native_error_.clear();

  if (!reader) {
    // Manual sink open without a local source URL: keep native device ready until a source is opened.
    return true;
  }

  auto state = std::make_shared<WorkerState>();
  state->paused = (session_.state() == beatglass::PlaybackState::paused);
  state->rendered_end_frame.store(startFrame, std::memory_order_relaxed);
  if (state->paused) {
    std::lock_guard<std::mutex> io_lk(native_io_mutex_);
    if (native_) (void)native_->pause();
  }
  worker_state_ = state;

  auto stop_token = state->stop_source.get_token();
  const auto weak_self = weak_self_;
  worker_ = std::jthread([this, weak_self, state, stop_token,
                          reader = std::move(reader), epoch, startFrame,
                          chunkSamples, actualChannels]() mutable {
    std::vector<float> decode_buf(chunkSamples);
    std::vector<float> render_buf(chunkSamples);
    std::uint64_t expected_frame = startFrame;

    while (!stop_token.stop_requested()) {
      {
        std::unique_lock<std::mutex> lk(state->mutex);
        state->cv.wait(lk, [&] {
          return stop_token.stop_requested() || !state->paused;
        });
        if (stop_token.stop_requested()) break;
      }

      beatglass::FileReadResult read_res;
      try {
        read_res = reader->read(decode_buf, stop_token);
      } catch (const std::exception& e) {
        if (!stop_token.stop_requested()) {
          beatglass::telemetry::record_metric(
              beatglass::telemetry::MetricId::playback_underruns, 1.0);
          const QString msg = QString::fromUtf8(e.what());
          QMetaObject::invokeMethod(weak_self, [weak_self, epoch, msg] {
            if (weak_self) weak_self->publishWorkerError(epoch, msg);
          }, Qt::QueuedConnection);
        }
        break;
      }

      if (read_res.status != beatglass::FileReadStatus::data) {
        break;
      }

      // Enforce strict epoch, channel, and frame continuity before submitting PCM to the sink.
      if (read_res.block.epoch != epoch ||
          read_res.block.first_frame != expected_frame ||
          read_res.block.format.channels != actualChannels ||
          read_res.block.samples.empty() ||
          (read_res.block.samples.size() % actualChannels) != 0) {
        break;
      }
      const std::uint64_t frames_in_block =
          read_res.block.samples.size() / actualChannels;

      bool wrote = false;
      bool aborted = false;
      while (!stop_token.stop_requested()) {
        {
          std::unique_lock<std::mutex> lk(state->mutex);
          state->cv.wait(lk, [&] {
            return stop_token.stop_requested() || !state->paused;
          });
          if (stop_token.stop_requested()) {
            aborted = true;
            break;
          }
        }
        std::lock_guard<std::mutex> io_lk(native_io_mutex_);
        if (stop_token.stop_requested()) {
          aborted = true;
          break;
        }
        {
          std::lock_guard<std::mutex> lk(state->mutex);
          if (state->paused) continue;
        }
        if (!native_ || !native_->submit(read_res.block)) {
          wrote = false;
          break;
        }
        wrote = native_->render(render_buf);
        break;
      }

      if (aborted || stop_token.stop_requested()) break;
      if (!wrote) {
        beatglass::telemetry::record_metric(
            beatglass::telemetry::MetricId::playback_underruns, 1.0);
        QMetaObject::invokeMethod(weak_self, [weak_self, epoch] {
          if (weak_self) {
            weak_self->publishWorkerError(
                epoch, QStringLiteral("Native playback sink write failed"));
          }
        }, Qt::QueuedConnection);
        break;
      }

      expected_frame += frames_in_block;
      state->rendered_end_frame.store(expected_frame, std::memory_order_release);
      if (!state->frame_notify_pending.exchange(true, std::memory_order_acq_rel)) {
        QMetaObject::invokeMethod(weak_self, [weak_self, state, epoch] {
          state->frame_notify_pending.store(false, std::memory_order_release);
          if (weak_self) {
            weak_self->publishWorkerFrame(
                epoch, state->rendered_end_frame.load(std::memory_order_acquire));
          }
        }, Qt::QueuedConnection);
      }
    }
  });

  return true;
}

void PlaybackSessionBridge::setDeviceId(int id) noexcept {
  if (device_id_ == id) return;
  device_id_ = id;
  if (native_running_ || worker_.joinable()) {
    stopNativeWorker();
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
  const bool had_native = native_running_;
  const int prev_rate = native_rate_ > 0 ? native_rate_ : 44100;
  const int prev_channels = native_channels_ > 0 ? native_channels_ : 2;
  const int prev_max = native_max_samples_ > 0 ? native_max_samples_ : 4096;
  const bool ok = session_.start(epoch);
  if (ok) {
    source_ = source;
    if (had_native) {
      (void)startNativeForCurrentSource(epoch, 0, prev_rate, prev_channels, prev_max);
    }
    emit sourceChanged(); emit epochChanged(); emit stateChanged(); emit changed();
  }
  return ok;
}

bool PlaybackSessionBridge::replaceSource(const QUrl& source, qulonglong epoch) {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::playback_command);
  span.set_attribute("beatglass.playback.action", "replace_source");
  span.set_attribute("beatglass.playback.epoch", static_cast<std::int64_t>(epoch));
  if (!source.isValid() || source.isEmpty() || !session_.replace(epoch)) return false;
  const bool had_native = native_running_;
  const int prev_rate = native_rate_ > 0 ? native_rate_ : 44100;
  const int prev_channels = native_channels_ > 0 ? native_channels_ : 2;
  const int prev_max = native_max_samples_ > 0 ? native_max_samples_ : 4096;
  stopNativeWorker();
  source_ = source;
  if (had_native) {
    (void)startNativeForCurrentSource(epoch, 0, prev_rate, prev_channels, prev_max);
    span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(native_rate_));
    span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(native_channels_));
  }
  emit sourceChanged(); emit epochChanged(); emit stateChanged(); emit changed();
  return true;
}

bool PlaybackSessionBridge::pause() {
  const bool ok = session_.pause();
  if (!ok) return false;
  if (native_running_) {
    if (worker_state_) {
      std::lock_guard<std::mutex> lk(worker_state_->mutex);
      worker_state_->paused = true;
    }
    bool driver_paused = true;
    {
      std::lock_guard<std::mutex> io_lk(native_io_mutex_);
      if (native_) driver_paused = native_->pause();
    }
    if (!driver_paused) {
      if (worker_state_) {
        {
          std::lock_guard<std::mutex> lk(worker_state_->mutex);
          worker_state_->paused = false;
        }
        worker_state_->cv.notify_all();
      }
      (void)session_.resume();
      return false;
    }
  }
  if (ok) { emit stateChanged(); emit changed(); }
  return true;
}

void PlaybackSessionBridge::stop() {
  session_.stop();
  stopNativeWorker();
  native_error_.clear();
  source_ = QUrl{}; emit sourceChanged(); emit epochChanged(); emit stateChanged(); emit changed();
}

bool PlaybackSessionBridge::seek(qulonglong frame, qulonglong epoch) {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::playback_command);
  span.set_attribute("beatglass.playback.action", "seek");
  span.set_attribute("beatglass.playback.frame", static_cast<std::int64_t>(frame));
  span.set_attribute("beatglass.playback.epoch", static_cast<std::int64_t>(epoch));
  const bool had_native = native_running_ && native_max_samples_ > 0;
  const int prev_rate = native_rate_ > 0 ? native_rate_ : 44100;
  const int prev_channels = native_channels_ > 0 ? native_channels_ : 2;
  const int prev_max = native_max_samples_ > 0 ? native_max_samples_ : 4096;
  const bool was_paused = session_.state() == beatglass::PlaybackState::paused;
  const bool ok = session_.seek(frame, epoch);
  if (!ok) beatglass::telemetry::record_metric(beatglass::telemetry::MetricId::playback_underruns, 1.0);
  if (ok) {
    stopNativeWorker();
    if (had_native) {
      (void)startNativeForCurrentSource(epoch, frame, prev_rate, prev_channels, prev_max);
      span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(native_rate_));
      span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(native_channels_));
    }
    if (was_paused) emit stateChanged();
  }
  if (ok) { emit epochChanged(); emit changed(); }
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
    stopNativeWorker();
    native_error_ = QStringLiteral("Selected output disappeared; choose another device and restart");
  }
  emit changed();
}

bool PlaybackSessionBridge::startNative(qulonglong epoch, int sampleRate, int channels, int maxSamples) {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::playback_command);
  span.set_attribute("beatglass.playback.action", "start_native");
  span.set_attribute("beatglass.playback.epoch", static_cast<std::int64_t>(epoch));
  native_epoch_ = epoch;
  native_rate_ = sampleRate;
  native_channels_ = channels;
  native_max_samples_ = maxSamples;
  const bool ok = startNativeForCurrentSource(
      epoch, session_.next_frame(), sampleRate, channels, maxSamples);
  if (ok) {
    span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(native_rate_));
    span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(native_channels_));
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
  if (native_running_) {
    bool driver_resumed = true;
    {
      std::lock_guard<std::mutex> io_lk(native_io_mutex_);
      if (native_) driver_resumed = native_->resume();
    }
    if (!driver_resumed) {
      (void)session_.pause();
      return false;
    }
    if (worker_state_) {
      {
        std::lock_guard<std::mutex> lk(worker_state_->mutex);
        worker_state_->paused = false;
      }
      worker_state_->cv.notify_all();
    }
  }
  if (ok) { emit stateChanged(); emit changed(); }
  return true;
}
