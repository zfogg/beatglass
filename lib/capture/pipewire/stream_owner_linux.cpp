// Linux-only PipeWire integration seam. Native construction remains provisional
// until a Linux host validates SPA negotiation and pw_stream callback timing.
#if defined(BEATGLASS_HAS_PIPEWIRE)
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include "beatglass/capture/detail/pipewire_stream_owner.hpp"
#include <pipewire/pipewire.h>
#include <pipewire/version.h>
#include <spa/buffer/buffer.h>
#include <spa/param/audio/format-utils.h>
#include <spa/param/param.h>
#include <atomic>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <ctime>

namespace beatglass::pipewire::detail {
// This translation unit intentionally isolates PipeWire headers and the
// pw_stream callback boundary from the portable StreamOwner contract. The
// callback must dequeue only bounded buffers and hand copied float PCM to
// MonitorStream; it must never allocate, block, or touch UI/database state.
static_assert(PW_VERSION_STREAM_EVENTS > 0, "PipeWire stream callback ABI required");
static_assert(SPA_PARAM_Format > 0, "SPA_PARAM_FORMAT negotiation required");

namespace {
std::uint64_t monotonic_time_ns(bool& valid) noexcept {
  timespec ts{};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0 && ts.tv_sec >= 0 && ts.tv_nsec >= 0) {
    valid = true;
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ULL +
           static_cast<std::uint64_t>(ts.tv_nsec);
  }
  valid = false;
  return 0;
}
} // namespace

class LinuxStreamOwner final : public StreamOwner {
public:
  ~LinuxStreamOwner() override { stop(); }

  bool connect(const Config& config, MonitorStream& handoff) override {
    if (active_.load(std::memory_order_acquire) || config.serial.empty() ||
        !config.sample_rate || !config.channels) {
      return false;
    }
    // Always tear down any residual native handles/loop/runtime from a prior
    // callback-errored stream before reconnecting so old PipeWire threads and
    // runtime refcounts can never leak or race with the new connection.
    teardown_native();
    acquire_runtime();
    runtime_acquired_ = true;
    // Verify the requested serial resolves to an actual Audio/Sink on the
    // running PipeWire daemon before opening the stream so unknown targets fail
    // closed instead of silently linking to a microphone or another sink.
    const auto snapshot = discover_sinks(std::chrono::milliseconds(500));
    if (!snapshot.error.empty() || !find_reidentified_sink(snapshot.sinks, config.serial, "")) {
      handoff.on_error(snapshot.error_code ? snapshot.error_code : -ENODEV);
      stop();
      return false;
    }
    handoff_ = &handoff;
    sample_rate_ = config.sample_rate;
    channels_ = config.channels;
    discontinuity_pending_ = false;
    clock_continuity_.reset();
    loop_ = pw_thread_loop_new("beatglass-pipewire", nullptr);
    if (!loop_) { stop(); return false; }
    context_ = pw_context_new(pw_thread_loop_get_loop(loop_), nullptr, 0);
    if (!context_) { stop(); return false; }
    core_ = pw_context_connect(context_, nullptr, 0);
    if (!core_) { stop(); return false; }
    // Ownership of props is transferred to pw_stream_new (freed by PipeWire on
    // stream destroy or failure). Request sink-monitor capture explicitly and
    // disable automatic WirePlumber rerouting so a vanishing target fails closed.
    pw_properties* props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_STREAM_CAPTURE_SINK, "true",
        PW_KEY_NODE_DONT_RECONNECT, "true",
        PW_KEY_TARGET_OBJECT, config.serial.c_str(),
        PW_KEY_NODE_NAME, "beatglass-monitor",
        nullptr);
    if (!props) { stop(); return false; }
    stream_ = pw_stream_new(core_, "beatglass-monitor", props);
    if (!stream_) { stop(); return false; }
    pw_stream_add_listener(stream_, &stream_hook_, &events, this);
    stream_listener_added_ = true;
    if (pw_thread_loop_start(loop_) < 0) { stop(); return false; }
    loop_started_ = true;
    std::uint8_t pod_buffer[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(pod_buffer, sizeof(pod_buffer));
    spa_audio_info_raw audio{};
    audio.format = SPA_AUDIO_FORMAT_F32;
    audio.rate = config.sample_rate;
    audio.channels = config.channels;
    const spa_pod* params[] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &audio)};
    pw_thread_loop_lock(loop_);
    active_.store(true, std::memory_order_release);
    const int connect_result = pw_stream_connect(
        stream_, PW_DIRECTION_INPUT, PW_ID_ANY,
        static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS),
        params, 1);
    pw_thread_loop_unlock(loop_);
    if (connect_result < 0) { stop(); return false; }
    return true;
  }

  bool connected() const noexcept override { return active_.load(std::memory_order_acquire); }

  bool process(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
               double source_sample_time, bool sample_time_valid, bool discontinuity,
               MonitorStream& handoff) noexcept override {
    if (!active_.load(std::memory_order_acquire)) return false;
    if (sample_rate_ != 0 && channels_ != 0) {
      return push_frame_aligned_chunks(samples, sample_rate_, channels_, host_time,
                                       host_time_valid, source_sample_time,
                                       sample_time_valid, discontinuity, handoff);
    }
    return handoff.push(samples, host_time, host_time_valid, discontinuity,
                        source_sample_time, sample_time_valid);
  }

  void report_error(int error_code, MonitorStream& handoff) noexcept override {
    active_.store(false, std::memory_order_release);
    handoff.on_error(error_code);
  }

  void stop() noexcept override {
    MonitorStream* old_handoff = handoff_;
    teardown_native();
    if (old_handoff) {
      old_handoff->stop();
    }
  }

private:
  void teardown_native() noexcept {
    active_.store(false, std::memory_order_release);
    if (loop_ && loop_started_) pw_thread_loop_lock(loop_);
    if (stream_) {
      if (stream_listener_added_) {
        spa_hook_remove(&stream_hook_);
        stream_listener_added_ = false;
      }
      pw_stream_disconnect(stream_);
      pw_stream_destroy(stream_);
      stream_ = nullptr;
    }
    if (loop_ && loop_started_) pw_thread_loop_unlock(loop_);
    // Stop and join the PipeWire thread loop before clearing handoff_ so no
    // concurrent RT process() or state_changed() callback can race with teardown.
    if (loop_ && loop_started_) {
      pw_thread_loop_stop(loop_);
      loop_started_ = false;
    }
    if (core_) { pw_core_disconnect(core_); core_ = nullptr; }
    if (context_) { pw_context_destroy(context_); context_ = nullptr; }
    if (loop_) {
      pw_thread_loop_destroy(loop_); loop_ = nullptr; loop_started_ = false;
    }
    handoff_ = nullptr;
    discontinuity_pending_ = false;
    clock_continuity_.reset();
    if (runtime_acquired_) {
      release_runtime();
      runtime_acquired_ = false;
    }
  }

  static void destroy(void* data) {
    auto& owner = *static_cast<LinuxStreamOwner*>(data);
    owner.active_.store(false, std::memory_order_release);
    if (owner.handoff_) owner.handoff_->on_error(-EPIPE);
  }

  static void param_changed(void* data, uint32_t id, const spa_pod* param) {
    auto& owner = *static_cast<LinuxStreamOwner*>(data);
    if (id == SPA_PARAM_Format) {
      if (!param) return;
      spa_audio_info_raw negotiated{};
      const bool valid = spa_format_audio_raw_parse(param, &negotiated) >= 0 &&
                         negotiated.format == SPA_AUDIO_FORMAT_F32 &&
                         negotiated.rate == owner.sample_rate_ &&
                         negotiated.channels == owner.channels_;
      if (valid) return;
      owner.active_.store(false, std::memory_order_release);
      if (owner.handoff_) owner.handoff_->on_error(-EPROTO);
    }
  }

  static void state_changed(void* data, enum pw_stream_state old_state,
                            enum pw_stream_state state, const char* error) {
    auto& owner = *static_cast<LinuxStreamOwner*>(data);
    // Ignore the initial UNCONNECTED -> CONNECTING -> PAUSED -> STREAMING path;
    // quiesce on ERROR, any transition back to UNCONNECTED (from CONNECTING,
    // PAUSED, or STREAMING), or post-streaming PAUSED.
    const bool disconnected =
        state == PW_STREAM_STATE_UNCONNECTED && old_state != PW_STREAM_STATE_UNCONNECTED;
    const bool stopped_streaming =
        old_state == PW_STREAM_STATE_STREAMING && state == PW_STREAM_STATE_PAUSED;
    if (state == PW_STREAM_STATE_ERROR || disconnected || stopped_streaming) {
      owner.active_.store(false, std::memory_order_release);
      if (owner.handoff_) owner.handoff_->on_error(error ? -EIO : -EPIPE);
    }
  }

  static void process(void* data) {
    auto& owner = *static_cast<LinuxStreamOwner*>(data);
    if (!owner.active_.load(std::memory_order_acquire) || !owner.stream_ || !owner.handoff_) return;
    auto* buffer = pw_stream_dequeue_buffer(owner.stream_);
    if (!buffer) return;
    if (!buffer->buffer || buffer->buffer->n_datas == 0 || !buffer->buffer->datas[0].data) {
      owner.active_.store(false, std::memory_order_release);
      if (owner.handoff_) owner.handoff_->on_error(-EINVAL);
      pw_stream_queue_buffer(owner.stream_, buffer);
      return;
    }
    const auto& data_block = buffer->buffer->datas[0];
    if (!data_block.chunk) {
      owner.discontinuity_pending_ = true;
      pw_stream_queue_buffer(owner.stream_, buffer);
      return;
    }
    const spa_chunk& chunk = *data_block.chunk;
    if ((chunk.flags & (SPA_CHUNK_FLAG_CORRUPTED | SPA_CHUNK_FLAG_EMPTY)) != 0) {
      owner.discontinuity_pending_ = true;
      pw_stream_queue_buffer(owner.stream_, buffer);
      return;
    }
    const auto sample_bytes = chunk.size;
    const auto offset = chunk.offset;
    const auto stride = chunk.stride;
    if (!valid_interleaved_f32_chunk(sample_bytes, offset, data_block.maxsize, stride, owner.channels_)) {
      owner.discontinuity_pending_ = true;
      pw_stream_queue_buffer(owner.stream_, buffer);
      return;
    }
    const auto* sample_data = static_cast<const std::byte*>(data_block.data) + offset;
    if (reinterpret_cast<std::uintptr_t>(sample_data) % alignof(float) != 0) {
      owner.discontinuity_pending_ = true;
      pw_stream_queue_buffer(owner.stream_, buffer);
      return;
    }

    // Query PipeWire's RT-safe stream timing snapshot for monotonic host clock
    // and graph tick evidence (no allocations or blocking locks).
    std::uint64_t host_time = 0;
    bool host_time_valid = false;
    double source_sample_time = 0.0;
    bool sample_time_valid = false;
    pw_time pw_clock{};
#if PW_CHECK_VERSION(0, 3, 50)
    const int time_rc = pw_stream_get_time_n(owner.stream_, &pw_clock, sizeof(pw_clock));
#else
    const int time_rc = pw_stream_get_time(owner.stream_, &pw_clock);
#endif
    if (time_rc == 0) {
      if (pw_clock.now > 0) {
        host_time = static_cast<std::uint64_t>(pw_clock.now);
        host_time_valid = true;
      }
      sample_time_valid = pw_ticks_to_stream_samples(
          static_cast<std::uint64_t>(pw_clock.ticks), pw_clock.rate.num, pw_clock.rate.denom,
          owner.sample_rate_, source_sample_time);
    }
    if (!host_time_valid) {
      host_time = monotonic_time_ns(host_time_valid);
    }

    const auto samples = std::span<const float>(
        reinterpret_cast<const float*>(sample_data), sample_bytes / sizeof(float));
    const std::uint64_t total_frames = samples.size() / owner.channels_;
    const bool tick_discontinuity = owner.clock_continuity_.observe(
        static_cast<std::uint64_t>(pw_clock.ticks), source_sample_time,
        sample_time_valid, total_frames);
    const bool discontinuity = owner.discontinuity_pending_ || tick_discontinuity;
    owner.discontinuity_pending_ = false;

    if (!push_frame_aligned_chunks(samples, owner.sample_rate_, owner.channels_,
                                   host_time, host_time_valid,
                                   source_sample_time, sample_time_valid,
                                   discontinuity, *owner.handoff_)) {
      owner.active_.store(false, std::memory_order_release);
      owner.handoff_->on_error(-ENOBUFS);
    }
    pw_stream_queue_buffer(owner.stream_, buffer);
  }

  static constexpr pw_stream_events events_ = {
      .version = PW_VERSION_STREAM_EVENTS,
      .destroy = destroy,
      .state_changed = state_changed,
      .param_changed = param_changed,
      .process = process,
  };
  static const pw_stream_events events;
  pw_thread_loop* loop_{};
  pw_context* context_{};
  pw_core* core_{};
  pw_stream* stream_{};
  spa_hook stream_hook_{};
  MonitorStream* handoff_{};
  std::atomic<bool> active_{false};
  bool loop_started_{false};
  bool stream_listener_added_{false};
  bool runtime_acquired_{false};
  bool discontinuity_pending_{false};
  PwClockContinuity clock_continuity_{};
  std::uint32_t sample_rate_{};
  std::uint32_t channels_{};
};

const pw_stream_events LinuxStreamOwner::events = LinuxStreamOwner::events_;

std::unique_ptr<StreamOwner> make_linux_stream_owner() { return std::make_unique<LinuxStreamOwner>(); }
} // namespace beatglass::pipewire::detail
#endif
