#include "beatglass/capture/linux_playback.hpp"
#if defined(BEATGLASS_HAS_PIPEWIRE)
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include <pipewire/pipewire.h>
#include <spa/buffer/buffer.h>
#include <spa/param/audio/format-utils.h>
#include <spa/param/param.h>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <vector>

namespace beatglass::linux_audio {
namespace {
class PipeWirePlaybackBackend final : public PlaybackBackend {
public:
  ~PipeWirePlaybackBackend() override { close(); }

  PlaybackBackendKind kind() const noexcept override { return PlaybackBackendKind::pipewire; }

  std::vector<PlaybackDevice> enumerate_devices() const override {
    std::vector<PlaybackDevice> devices;
    const auto discovery = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(500));
    if (!discovery.error.empty()) return devices;
    devices.reserve(discovery.sinks.size());
    int id = 0;
    for (const auto& sink : discovery.sinks) {
      devices.push_back(PlaybackDevice{
          id++,
          PlaybackBackendKind::pipewire,
          sink.serial,
          sink.description.empty() ? sink.name : sink.description,
          sink.is_default,
      });
    }
    return devices;
  }

  bool open(const std::string& native_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    if (!rate || !channels || !max_samples) {
      error = "Invalid PipeWire playback format";
      return false;
    }
    beatglass::pipewire::detail::acquire_runtime();
    runtime_acquired_ = true;

    rate_ = rate;
    channels_ = channels;
    default_frames_ = std::max<std::size_t>(1, max_samples / channels);
    // Preallocate a bounded SPSC float ring (at least 4 blocks or ~0.5s) before
    // starting the RT callback so the callback never allocates or blocks.
    const std::size_t min_ring = std::max<std::size_t>(
        max_samples * 4, static_cast<std::size_t>(rate) * channels / 2);
    ring_capacity_ = ((min_ring + channels - 1) / channels) * channels + channels;
    ring_.assign(ring_capacity_, 0.0f);
    read_pos_.store(0, std::memory_order_relaxed);
    write_pos_.store(0, std::memory_order_relaxed);
    paused_.store(false, std::memory_order_relaxed);

    loop_ = pw_thread_loop_new("beatglass-pw-playback", nullptr);
    if (!loop_) { error = "Could not create PipeWire playback loop"; close(); return false; }
    context_ = pw_context_new(pw_thread_loop_get_loop(loop_), nullptr, 0);
    if (!context_) { error = "Could not create PipeWire playback context"; close(); return false; }
    core_ = pw_context_connect(context_, nullptr, 0);
    if (!core_) { error = "Could not connect to PipeWire daemon"; close(); return false; }

    pw_properties* props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Playback",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_NODE_NAME, "beatglass-playback",
        nullptr);
    if (!props) { error = "Could not allocate PipeWire stream properties"; close(); return false; }
    if (!native_id.empty()) {
      pw_properties_set(props, PW_KEY_TARGET_OBJECT, native_id.c_str());
    }
    stream_ = pw_stream_new(core_, "beatglass-playback", props);
    if (!stream_) { error = "Could not create PipeWire playback stream"; close(); return false; }
    pw_stream_add_listener(stream_, &stream_hook_, &kStreamEvents, this);
    listener_added_ = true;

    if (pw_thread_loop_start(loop_) < 0) {
      error = "Could not start PipeWire playback thread loop";
      close();
      return false;
    }
    loop_started_ = true;

    std::uint8_t pod_buffer[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(pod_buffer, sizeof(pod_buffer));
    spa_audio_info_raw audio{};
    audio.format = SPA_AUDIO_FORMAT_F32;
    audio.rate = rate;
    audio.channels = channels;
    const spa_pod* params[] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &audio)};

    pw_thread_loop_lock(loop_);
    open_.store(true, std::memory_order_release);
    const int rc = pw_stream_connect(
        stream_, PW_DIRECTION_OUTPUT, PW_ID_ANY,
        static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS),
        params, 1);
    pw_thread_loop_unlock(loop_);
    if (rc < 0) {
      error = "Could not connect PipeWire playback stream";
      close();
      return false;
    }
    error.clear();
    return true;
  }

  bool write(std::span<const float> samples) noexcept override {
    if (!open_.load(std::memory_order_acquire) || samples.empty() || !channels_ ||
        samples.size() % channels_ != 0) {
      return false;
    }
    const std::size_t cap = ring_capacity_;
    if (cap <= channels_) return false;
    const std::size_t r = read_pos_.load(std::memory_order_acquire);
    std::size_t w = write_pos_.load(std::memory_order_relaxed);
    const std::size_t used = (w >= r) ? (w - r) : (cap - r + w);
    const std::size_t free_space = cap - 1 - used;
    if (samples.size() > free_space) return false;
    const std::size_t first = std::min(samples.size(), cap - w);
    std::memcpy(ring_.data() + w, samples.data(), first * sizeof(float));
    if (samples.size() > first) {
      std::memcpy(ring_.data(), samples.data() + first, (samples.size() - first) * sizeof(float));
    }
    w = (w + samples.size()) % cap;
    write_pos_.store(w, std::memory_order_release);
    return true;
  }

  bool pause() noexcept override {
    if (!open_.load(std::memory_order_acquire) || !loop_ || !stream_) return false;
    pw_thread_loop_lock(loop_);
    const int rc = (open_.load(std::memory_order_acquire) && stream_)
                       ? pw_stream_set_active(stream_, false)
                       : -EINVAL;
    if (rc >= 0) {
      paused_.store(true, std::memory_order_release);
    }
    pw_thread_loop_unlock(loop_);
    return rc >= 0;
  }

  bool resume() noexcept override {
    if (!open_.load(std::memory_order_acquire) || !loop_ || !stream_) return false;
    pw_thread_loop_lock(loop_);
    const int rc = (open_.load(std::memory_order_acquire) && stream_)
                       ? pw_stream_set_active(stream_, true)
                       : -EINVAL;
    if (rc >= 0) {
      paused_.store(false, std::memory_order_release);
    }
    pw_thread_loop_unlock(loop_);
    return rc >= 0;
  }

  void close() noexcept override {
    open_.store(false, std::memory_order_release);
    paused_.store(false, std::memory_order_release);
    if (loop_ && loop_started_) pw_thread_loop_lock(loop_);
    if (stream_) {
      if (listener_added_) {
        spa_hook_remove(&stream_hook_);
        listener_added_ = false;
      }
      pw_stream_disconnect(stream_);
      pw_stream_destroy(stream_);
      stream_ = nullptr;
    }
    if (loop_ && loop_started_) pw_thread_loop_unlock(loop_);
    if (loop_ && loop_started_) {
      pw_thread_loop_stop(loop_);
      loop_started_ = false;
    }
    if (core_) { pw_core_disconnect(core_); core_ = nullptr; }
    if (context_) { pw_context_destroy(context_); context_ = nullptr; }
    if (loop_) { pw_thread_loop_destroy(loop_); loop_ = nullptr; }
    ring_.clear();
    ring_capacity_ = 0;
    default_frames_ = 0;
    channels_ = 0;
    rate_ = 0;
    read_pos_.store(0, std::memory_order_relaxed);
    write_pos_.store(0, std::memory_order_relaxed);
    if (runtime_acquired_) {
      beatglass::pipewire::detail::release_runtime();
      runtime_acquired_ = false;
    }
  }

  bool is_open() const noexcept override { return open_.load(std::memory_order_acquire); }

private:
  static void on_destroy(void* data) {
    auto& self = *static_cast<PipeWirePlaybackBackend*>(data);
    self.open_.store(false, std::memory_order_release);
  }

  static void on_param_changed(void* data, uint32_t id, const spa_pod* param) {
    auto& self = *static_cast<PipeWirePlaybackBackend*>(data);
    if (id != SPA_PARAM_Format || !param) return;
    spa_audio_info_raw negotiated{};
    const bool valid = spa_format_audio_raw_parse(param, &negotiated) >= 0 &&
                       negotiated.format == SPA_AUDIO_FORMAT_F32 &&
                       negotiated.rate == self.rate_ &&
                       negotiated.channels == self.channels_;
    if (!valid) {
      self.open_.store(false, std::memory_order_release);
    }
  }

  static void on_state_changed(void* data, enum pw_stream_state old_state,
                               enum pw_stream_state state, const char*) {
    auto& self = *static_cast<PipeWirePlaybackBackend*>(data);
    const bool disconnected =
        state == PW_STREAM_STATE_UNCONNECTED && old_state != PW_STREAM_STATE_UNCONNECTED;
    if (state == PW_STREAM_STATE_ERROR || disconnected) {
      self.open_.store(false, std::memory_order_release);
    }
  }

  static void on_process(void* data) {
    auto& self = *static_cast<PipeWirePlaybackBackend*>(data);
    if (!self.stream_) return;
    pw_buffer* pw_buf = pw_stream_dequeue_buffer(self.stream_);
    if (!pw_buf) return;
    if (!pw_buf->buffer || pw_buf->buffer->n_datas == 0 || !pw_buf->buffer->datas[0].data ||
        !pw_buf->buffer->datas[0].chunk) {
      pw_stream_queue_buffer(self.stream_, pw_buf);
      return;
    }
    auto& d = pw_buf->buffer->datas[0];
    const std::size_t frame_bytes = static_cast<std::size_t>(self.channels_) * sizeof(float);
    if (frame_bytes == 0 || d.maxsize < frame_bytes) {
      pw_stream_queue_buffer(self.stream_, pw_buf);
      return;
    }
    std::size_t max_frames = d.maxsize / frame_bytes;
    if (pw_buf->requested > 0) {
      max_frames = std::min<std::size_t>(max_frames, static_cast<std::size_t>(pw_buf->requested));
    } else if (self.default_frames_ > 0) {
      max_frames = std::min<std::size_t>(max_frames, self.default_frames_);
    }
    const std::size_t target_samples = max_frames * self.channels_;
    auto* dst = static_cast<float*>(d.data);
    std::size_t copied = 0;

    if (self.open_.load(std::memory_order_acquire) && !self.paused_.load(std::memory_order_acquire) &&
        self.ring_capacity_ > 0) {
      const std::size_t w = self.write_pos_.load(std::memory_order_acquire);
      std::size_t r = self.read_pos_.load(std::memory_order_relaxed);
      const std::size_t avail = (w >= r) ? (w - r) : (self.ring_capacity_ - r + w);
      const std::size_t aligned_avail = (avail / self.channels_) * self.channels_;
      copied = std::min(target_samples, aligned_avail);
      if (copied > 0) {
        const std::size_t first = std::min(copied, self.ring_capacity_ - r);
        std::memcpy(dst, self.ring_.data() + r, first * sizeof(float));
        if (copied > first) {
          std::memcpy(dst + first, self.ring_.data(), (copied - first) * sizeof(float));
        }
        r = (r + copied) % self.ring_capacity_;
        self.read_pos_.store(r, std::memory_order_release);
      }
    }
    if (copied < target_samples) {
      std::memset(dst + copied, 0, (target_samples - copied) * sizeof(float));
    }
    d.chunk->offset = 0;
    d.chunk->stride = static_cast<int32_t>(frame_bytes);
    d.chunk->size = static_cast<uint32_t>(target_samples * sizeof(float));
    pw_stream_queue_buffer(self.stream_, pw_buf);
  }

  static constexpr pw_stream_events kStreamEvents = {
      .version = PW_VERSION_STREAM_EVENTS,
      .destroy = on_destroy,
      .state_changed = on_state_changed,
      .param_changed = on_param_changed,
      .process = on_process,
  };

  pw_thread_loop* loop_{};
  pw_context* context_{};
  pw_core* core_{};
  pw_stream* stream_{};
  spa_hook stream_hook_{};
  bool loop_started_{false};
  bool listener_added_{false};
  bool runtime_acquired_{false};
  std::uint32_t rate_{};
  std::uint16_t channels_{};
  std::size_t default_frames_{};
  std::vector<float> ring_;
  std::size_t ring_capacity_{};
  std::atomic<std::size_t> read_pos_{0};
  std::atomic<std::size_t> write_pos_{0};
  std::atomic<bool> open_{false};
  std::atomic<bool> paused_{false};
};
} // namespace

std::unique_ptr<PlaybackBackend> make_pipewire_playback_backend() {
  return std::make_unique<PipeWirePlaybackBackend>();
}
} // namespace beatglass::linux_audio
#else
namespace beatglass::linux_audio {
std::unique_ptr<PlaybackBackend> make_pipewire_playback_backend() { return nullptr; }
} // namespace beatglass::linux_audio
#endif
