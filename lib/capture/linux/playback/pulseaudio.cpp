#include "beatglass/capture/linux_playback.hpp"
#if defined(BEATGLASS_HAS_PULSEAUDIO)
#include <pulse/pulseaudio.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace beatglass::linux_audio {
namespace {
constexpr std::chrono::milliseconds kProbeTimeout{1000};
constexpr std::chrono::milliseconds kControlTimeout{2000};

// Must be called while pa_threaded_mainloop_lock(ml) is held.
template <typename Predicate>
bool wait_with_timeout(pa_threaded_mainloop* ml, std::chrono::milliseconds timeout,
                       Predicate&& pred) noexcept {
  if (pred()) return true;
  pa_mainloop_api* api = pa_threaded_mainloop_get_api(ml);
  if (!api || !api->time_new || !api->time_free) return pred();
  struct TimeoutState {
    pa_threaded_mainloop* ml{};
    bool expired{false};
  } timer_state{ml};
  struct timeval tv{};
  pa_gettimeofday(&tv);
  pa_timeval_add(&tv, static_cast<pa_usec_t>(timeout.count()) * PA_USEC_PER_MSEC);
  pa_time_event* timer = api->time_new(
      api, &tv,
      [](pa_mainloop_api*, pa_time_event*, const struct timeval*, void* ud) {
        auto& t = *static_cast<TimeoutState*>(ud);
        t.expired = true;
        pa_threaded_mainloop_signal(t.ml, 0);
      },
      &timer_state);
  if (!timer) return pred();
  while (!pred() && !timer_state.expired) {
    pa_threaded_mainloop_wait(ml);
  }
  api->time_free(timer);
  return pred();
}

class PulseAudioPlaybackBackend final : public PlaybackBackend {
public:
  ~PulseAudioPlaybackBackend() override { close(); }

  PlaybackBackendKind kind() const noexcept override { return PlaybackBackendKind::pulseaudio; }

  std::vector<PlaybackDevice> enumerate_devices() const override {
    std::vector<PlaybackDevice> devices;
    pa_threaded_mainloop* ml = pa_threaded_mainloop_new();
    if (!ml) return devices;
    pa_context* ctx = pa_context_new(pa_threaded_mainloop_get_api(ml), "beatglass-probe");
    if (!ctx) { pa_threaded_mainloop_free(ml); return devices; }

    struct ProbeState {
      pa_threaded_mainloop* ml{};
      std::string default_sink;
      std::vector<PlaybackDevice> sinks;
      bool done{false};
      bool ready{false};
      bool failed{false};
    } state{ml};

    pa_context_set_state_callback(ctx, [](pa_context* c, void* ud) {
      auto& st = *static_cast<ProbeState*>(ud);
      const auto s = pa_context_get_state(c);
      if (s == PA_CONTEXT_READY) {
        st.ready = true;
        pa_threaded_mainloop_signal(st.ml, 0);
      } else if (s == PA_CONTEXT_FAILED || s == PA_CONTEXT_TERMINATED) {
        st.failed = true;
        pa_threaded_mainloop_signal(st.ml, 0);
      }
    }, &state);

    pa_threaded_mainloop_lock(ml);
    if (pa_threaded_mainloop_start(ml) < 0) {
      pa_context_set_state_callback(ctx, nullptr, nullptr);
      pa_threaded_mainloop_unlock(ml);
      pa_context_unref(ctx);
      pa_threaded_mainloop_free(ml);
      return devices;
    }
    if (pa_context_connect(ctx, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0) {
      pa_context_set_state_callback(ctx, nullptr, nullptr);
      pa_threaded_mainloop_unlock(ml);
      pa_threaded_mainloop_stop(ml);
      pa_context_unref(ctx);
      pa_threaded_mainloop_free(ml);
      return devices;
    }
    wait_with_timeout(ml, kProbeTimeout, [&] { return state.ready || state.failed; });

    if (state.ready && !state.failed) {
      if (pa_operation* op = pa_context_get_server_info(ctx, [](pa_context*, const pa_server_info* info, void* ud) {
            auto& st = *static_cast<ProbeState*>(ud);
            if (info && info->default_sink_name) st.default_sink = info->default_sink_name;
            st.done = true;
            pa_threaded_mainloop_signal(st.ml, 0);
          }, &state)) {
        wait_with_timeout(ml, kProbeTimeout, [&] { return state.done || state.failed; });
        if (!state.done) {
          pa_operation_cancel(op);
        }
        pa_operation_unref(op);
      }
      if (!state.failed && state.done) {
        state.done = false;
        if (pa_operation* op = pa_context_get_sink_info_list(ctx, [](pa_context*, const pa_sink_info* info, int eol, void* ud) {
              auto& st = *static_cast<ProbeState*>(ud);
              if (eol != 0) {
                st.done = true;
                pa_threaded_mainloop_signal(st.ml, 0);
                return;
              }
              if (info && info->name && *info->name) {
                PlaybackDevice dev;
                dev.id = static_cast<int>(st.sinks.size());
                dev.backend = PlaybackBackendKind::pulseaudio;
                dev.native_id = info->name;
                dev.name = (info->description && *info->description) ? info->description : info->name;
                dev.is_default = (!st.default_sink.empty() && st.default_sink == info->name);
                st.sinks.push_back(std::move(dev));
              }
            }, &state)) {
          wait_with_timeout(ml, kProbeTimeout, [&] { return state.done || state.failed; });
          if (!state.done) {
            pa_operation_cancel(op);
          }
          pa_operation_unref(op);
        }
      }
    }
    pa_context_set_state_callback(ctx, nullptr, nullptr);
    pa_context_disconnect(ctx);
    pa_threaded_mainloop_unlock(ml);
    pa_threaded_mainloop_stop(ml);
    pa_context_unref(ctx);
    pa_threaded_mainloop_free(ml);
    return state.sinks;
  }

  bool open(const std::string& native_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    std::lock_guard<std::mutex> lock(mutex_);
    close_locked();
    if (!rate || !channels || !max_samples || channels > PA_CHANNELS_MAX) {
      error = "Invalid PulseAudio playback format";
      return false;
    }
    mainloop_ = pa_threaded_mainloop_new();
    if (!mainloop_) { error = "Could not create PulseAudio mainloop"; return false; }
    context_ = pa_context_new(pa_threaded_mainloop_get_api(mainloop_), "beatglass");
    if (!context_) { error = "Could not create PulseAudio context"; close_locked(); return false; }

    ctx_ready_ = false;
    ctx_failed_ = false;
    pa_context_set_state_callback(context_, [](pa_context* c, void* ud) {
      auto& self = *static_cast<PulseAudioPlaybackBackend*>(ud);
      const auto s = pa_context_get_state(c);
      if (s == PA_CONTEXT_READY) {
        self.ctx_ready_ = true;
        pa_threaded_mainloop_signal(self.mainloop_, 0);
      } else if (s == PA_CONTEXT_FAILED || s == PA_CONTEXT_TERMINATED) {
        self.ctx_failed_ = true;
        self.open_.store(false, std::memory_order_release);
        pa_threaded_mainloop_signal(self.mainloop_, 0);
      }
    }, this);

    pa_threaded_mainloop_lock(mainloop_);
    if (pa_threaded_mainloop_start(mainloop_) < 0) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "Could not start PulseAudio mainloop";
      close_locked();
      return false;
    }
    loop_started_ = true;
    if (pa_context_connect(context_, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "Could not connect to PulseAudio server";
      close_locked();
      return false;
    }
    wait_with_timeout(mainloop_, kControlTimeout, [&] { return ctx_ready_ || ctx_failed_; });
    if (!ctx_ready_) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "PulseAudio context failed to become ready";
      close_locked();
      return false;
    }

    pa_sample_spec spec{};
    spec.format = PA_SAMPLE_FLOAT32NE;
    spec.rate = rate;
    spec.channels = static_cast<uint8_t>(channels);
    if (!pa_sample_spec_valid(&spec)) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "Unsupported PulseAudio sample specification";
      close_locked();
      return false;
    }

    stream_ = pa_stream_new(context_, "Beatglass playback", &spec, nullptr);
    if (!stream_) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "Could not create PulseAudio playback stream";
      close_locked();
      return false;
    }
    stream_ready_ = false;
    stream_failed_ = false;
    pa_stream_set_state_callback(stream_, [](pa_stream* s, void* ud) {
      auto& self = *static_cast<PulseAudioPlaybackBackend*>(ud);
      const auto st = pa_stream_get_state(s);
      if (st == PA_STREAM_READY) {
        self.stream_ready_ = true;
        pa_threaded_mainloop_signal(self.mainloop_, 0);
      } else if (st == PA_STREAM_FAILED || st == PA_STREAM_TERMINATED) {
        self.stream_failed_ = true;
        self.open_.store(false, std::memory_order_release);
        pa_threaded_mainloop_signal(self.mainloop_, 0);
      }
    }, this);

    pa_buffer_attr attr{};
    const std::size_t target_samples = std::max<std::size_t>(
        max_samples * 4, static_cast<std::size_t>(rate) * channels / 4);
    attr.maxlength = static_cast<uint32_t>(-1);
    attr.tlength = static_cast<uint32_t>(target_samples * sizeof(float));
    attr.prebuf = static_cast<uint32_t>(-1);
    attr.minreq = static_cast<uint32_t>(-1);
    const char* device = native_id.empty() ? nullptr : native_id.c_str();
    const int rc = pa_stream_connect_playback(
        stream_, device, &attr,
        static_cast<pa_stream_flags_t>(PA_STREAM_ADJUST_LATENCY | PA_STREAM_INTERPOLATE_TIMING),
        nullptr, nullptr);
    if (rc < 0) {
      pa_threaded_mainloop_unlock(mainloop_);
      error = "Could not connect PulseAudio playback stream";
      close_locked();
      return false;
    }
    wait_with_timeout(mainloop_, kControlTimeout, [&] { return stream_ready_ || stream_failed_; });
    pa_threaded_mainloop_unlock(mainloop_);
    if (!stream_ready_) {
      error = "PulseAudio playback stream failed to become ready";
      close_locked();
      return false;
    }

    channels_ = channels;
    open_.store(true, std::memory_order_release);
    error.clear();
    return true;
  }

  bool write(std::span<const float> samples) noexcept override {
    if (samples.empty()) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!open_.load(std::memory_order_acquire) || !mainloop_ || !stream_ ||
        !channels_ || samples.size() % channels_ != 0) {
      return false;
    }
    const std::size_t bytes = samples.size() * sizeof(float);
    pa_threaded_mainloop_lock(mainloop_);
    if (!open_.load(std::memory_order_acquire) || !stream_) {
      pa_threaded_mainloop_unlock(mainloop_);
      return false;
    }
    const std::size_t writable = pa_stream_writable_size(stream_);
    if (writable == static_cast<std::size_t>(-1) || writable < bytes) {
      pa_threaded_mainloop_unlock(mainloop_);
      return false;
    }
    const int rc = pa_stream_write(
        stream_, samples.data(), bytes, nullptr, 0, PA_SEEK_RELATIVE);
    pa_threaded_mainloop_unlock(mainloop_);
    return rc == 0;
  }

  bool pause() noexcept override { return set_corked(true); }
  bool resume() noexcept override { return set_corked(false); }

  void close() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    close_locked();
  }

  bool is_open() const noexcept override { return open_.load(std::memory_order_acquire); }

private:
  void close_locked() noexcept {
    open_.store(false, std::memory_order_release);
    if (mainloop_ && loop_started_) pa_threaded_mainloop_lock(mainloop_);
    if (stream_) {
      pa_stream_set_state_callback(stream_, nullptr, nullptr);
      pa_stream_disconnect(stream_);
      pa_stream_unref(stream_);
      stream_ = nullptr;
    }
    if (context_) {
      pa_context_set_state_callback(context_, nullptr, nullptr);
      pa_context_disconnect(context_);
      pa_context_unref(context_);
      context_ = nullptr;
    }
    if (mainloop_ && loop_started_) {
      pa_threaded_mainloop_unlock(mainloop_);
      pa_threaded_mainloop_stop(mainloop_);
      loop_started_ = false;
    }
    if (mainloop_) {
      pa_threaded_mainloop_free(mainloop_);
      mainloop_ = nullptr;
    }
    channels_ = 0;
  }

  bool set_corked(bool cork) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!open_.load(std::memory_order_acquire) || !mainloop_ || !stream_) return false;
    pa_threaded_mainloop_lock(mainloop_);
    if (!open_.load(std::memory_order_acquire) || !stream_) {
      pa_threaded_mainloop_unlock(mainloop_);
      return false;
    }
    struct CorkState {
      pa_threaded_mainloop* ml{};
      bool done{false};
      bool ok{false};
    } st{mainloop_};
    pa_operation* op = pa_stream_cork(stream_, cork ? 1 : 0, [](pa_stream*, int success, void* ud) {
      auto& s = *static_cast<CorkState*>(ud);
      s.ok = (success != 0);
      s.done = true;
      pa_threaded_mainloop_signal(s.ml, 0);
    }, &st);
    if (op) {
      wait_with_timeout(mainloop_, kControlTimeout, [&] {
        return st.done || !open_.load(std::memory_order_acquire);
      });
      if (!st.done) {
        pa_operation_cancel(op);
      }
      pa_operation_unref(op);
    }
    pa_threaded_mainloop_unlock(mainloop_);
    return st.done && st.ok;
  }

  mutable std::mutex mutex_;
  pa_threaded_mainloop* mainloop_{};
  pa_context* context_{};
  pa_stream* stream_{};
  bool loop_started_{false};
  bool ctx_ready_{false};
  bool ctx_failed_{false};
  bool stream_ready_{false};
  bool stream_failed_{false};
  std::uint16_t channels_{};
  std::atomic<bool> open_{false};
};
} // namespace

std::unique_ptr<PlaybackBackend> make_pulseaudio_playback_backend() {
  return std::make_unique<PulseAudioPlaybackBackend>();
}
} // namespace beatglass::linux_audio
#else
namespace beatglass::linux_audio {
std::unique_ptr<PlaybackBackend> make_pulseaudio_playback_backend() { return nullptr; }
} // namespace beatglass::linux_audio
#endif
