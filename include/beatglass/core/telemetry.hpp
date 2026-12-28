#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace beatglass::telemetry {

/**
 * Fixed operation catalog emitted as OpenTelemetry spans and operation metrics.
 *
 * Span names use the ``beatglass.<subsystem>.<operation>`` convention.
 * Operations marked realtime in the backing catalog are head-sampled and
 * rate-limited; non-realtime operations are always sampled unless disabled.
 *
 * Provisional interface: operation identifiers may expand as additional
 * Beatglass subsystems gain instrumentation.
 */
enum class OperationId : std::size_t {
  cli_run = 0,
  desktop_startup,
  library_admit,
  library_analysis,
  library_fingerprint,
  library_publish,
  library_catalog_scan,
  library_storage_open,
  dsp_file_analyze,
  dsp_file_read,
  dsp_music_replay,
  dsp_waveform_extract,
  viz_render,
  capture_connect,
  capture_discontinuity,
  tracking_reacquire,
  playback_command,
  overlay_update,
  watchdog_deadlock,
  count,
};

/**
 * Fixed metric catalog for bounded-cardinality Beatglass telemetry.
 *
 * Recording metrics is thread-safe and allocation-free on consumer, worker,
 * and UI threads. Real-time audio capture callbacks must never call telemetry
 * APIs directly; consumer threads observe lock-free counters (such as
 * ``AudioQueue::size`` and ``AudioQueue::dropped_frames``) and publish them.
 */
enum class MetricId : std::size_t {
  capture_dropped_frames = 0,
  capture_queue_depth,
  capture_discontinuities,
  tracking_acquisition_ms,
  library_queue_depth,
  library_queue_capacity,
  library_cache_hits,
  library_cache_misses,
  library_publish_conflicts,
  library_retryable_runs,
  dsp_realtime_factor,
  viz_frame_duration_ms,
  playback_underruns,
  process_rss_bytes,
  watchdog_blocked_threads,
  count,
};

/**
 * Severity levels for correlated OpenTelemetry log records.
 */
enum class LogSeverity : int {
  trace = 1,
  debug = 5,
  info = 9,
  warn = 13,
  error = 17,
  fatal = 21,
};

/**
 * Explicit operation completion outcome attached to spans.
 *
 * Cancellation and deferral do not mark a span as an error.
 */
enum class Outcome : int {
  success = 0,
  error = 1,
  cancelled = 2,
  deferred = 3,
};

/**
 * Value-copyable trace context for propagating parent spans across thread
 * boundaries such as ``JobExecutor`` queues.
 *
 * Contains no pointers or ownership handles; safe to copy into queued tasks.
 */
struct TraceContext {
  std::array<std::uint8_t, 16> trace_id{};
  std::array<std::uint8_t, 8> span_id{};
  bool valid{false};
  bool sampled{false};
  bool realtime{false};
};

/**
 * Snapshot reported by an optional non-blocking stall/deadlock watchdog.
 *
 * Callbacks must never block, allocate, or hold application locks on return.
 */
struct WatchdogObservation {
  std::size_t blocked_threads{0};
  std::uint64_t wait_ns{0};
  bool limited{false};
  TraceContext parent{};
};

/**
 * Configuration for initializing a process-wide telemetry session.
 *
 * Standard ``OTEL_*`` environment variables override application defaults.
 * Unless ``enable_default_endpoint`` is true or an OTLP endpoint environment
 * variable (or ``BEATGLASS_OTEL=1``) is present, telemetry remains inactive
 * with zero network or background-thread overhead.
 */
struct TelemetryConfig {
  std::string service_name{"beatglass"};
  std::string service_version{"0.1.0"};
  std::string command_name{};
  std::string default_endpoint{"http://127.0.0.1:28085"};
  int argc{0};
  const char* const* argv{nullptr};
  bool enable_default_endpoint{false};
  bool redact_command_args{true};
  double realtime_sample_rate{0.10};
  std::uint32_t realtime_max_per_second{20};
  std::uint32_t metrics_interval_ms{5000};
  std::uint32_t tick_interval_ms{100};
  bool (*watchdog_snapshot)(void* context, WatchdogObservation* out){nullptr};
  void* watchdog_context{nullptr};
};

/**
 * Return whether Beatglass was compiled with OpenTelemetry support enabled.
 */
bool compiled_in() noexcept;

/**
 * Return whether an active telemetry session is currently installed.
 */
bool active() noexcept;

/**
 * Return the current thread's active trace context, or an invalid context if
 * no span is active or telemetry is disabled.
 */
TraceContext current_context() noexcept;

/**
 * Record a sample for a metric in the fixed catalog.
 *
 * Thread-safe and allocation-free when active; a no-op when inactive or when
 * the value is invalid for the metric kind. Never call from real-time audio
 * capture callbacks.
 */
void record_metric(MetricId metric, double value) noexcept;

/**
 * Emit a log record correlated to the current thread's active span, if any.
 *
 * Safe to call when telemetry is inactive (no-op). Never call from real-time
 * audio capture callbacks.
 */
void log(LogSeverity severity, std::string_view body, const char* file = nullptr, int line = 0,
         const char* function = nullptr) noexcept;

/**
 * RAII OpenTelemetry span scope owned by the creating thread.
 *
 * Starts a span on construction when a ``TelemetrySession`` is active and ends
 * it on destruction unless ``end()`` or ``cancel()`` was already called.
 * Non-copyable, movable, and safe as a no-op when telemetry is disabled.
 * Never construct inside real-time audio capture callbacks.
 */
class SpanScope {
public:
  /** Construct an inactive span scope. */
  SpanScope() noexcept;

  /**
   * Start a span for ``operation``, inheriting the current thread context or
   * an explicit cross-thread ``parent`` context.
   */
  explicit SpanScope(OperationId operation, const TraceContext* parent = nullptr) noexcept;

  /**
   * Start a retained error/diagnostic span even when a realtime parent was not
   * head-sampled, subject to bounded rate limits.
   */
  static SpanScope retained(OperationId operation, const TraceContext* parent = nullptr) noexcept;

  ~SpanScope() noexcept;
  SpanScope(const SpanScope&) = delete;
  SpanScope& operator=(const SpanScope&) = delete;
  SpanScope(SpanScope&& other) noexcept;
  SpanScope& operator=(SpanScope&& other) noexcept;

  /** Return whether this scope currently owns an active span. */
  bool is_active() const noexcept;

  /** Return this span's context for cross-thread propagation. */
  TraceContext context() const noexcept;

  /** Return elapsed monotonic nanoseconds since this span started (via ``gotel_scope_elapsed_ns``), or 0 when inactive. */
  std::uint64_t elapsed_ns() const noexcept;

  /** Return elapsed milliseconds since this span started, or 0.0 when inactive. */
  double elapsed_ms() const noexcept;

  /** Return elapsed seconds since this span started, or 0.0 when inactive. */
  double elapsed_s() const noexcept;

  /** Set a string attribute on the span. */
  void set_attribute(std::string_view key, std::string_view value) noexcept;

  /** Set a C-string attribute on the span (null pointers are ignored). */
  void set_attribute(std::string_view key, const char* value) noexcept;

  /** Set a signed 64-bit integer attribute on the span. */
  void set_attribute(std::string_view key, std::int64_t value) noexcept;

  /** Set a floating-point attribute on the span. */
  void set_attribute(std::string_view key, double value) noexcept;

  /** Set a boolean attribute on the span. */
  void set_attribute(std::string_view key, bool value) noexcept;

  /** Record an explicit completion outcome without marking cancellation as an error. */
  void set_outcome(Outcome outcome, std::string_view error_type = {}) noexcept;

  /** Mark the span as failed with a structured error type and message. */
  void set_error(std::string_view error_type, std::string_view message) noexcept;

  /** End the span immediately and submit it for export. */
  void end() noexcept;

  /** Cancel the span without exporting it. */
  void cancel() noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

/**
 * Process-wide RAII owner for the Beatglass OpenTelemetry exporter and single
 * non-realtime background tick thread.
 *
 * Construct once near ``main()`` startup and destroy after all worker threads
 * have stopped. Destruction stops the tick thread, drains buffered telemetry,
 * and releases exporter resources cleanly.
 */
class TelemetrySession {
public:
  /** Initialize and install a telemetry session according to ``config`` and ``OTEL_*`` environment variables. */
  explicit TelemetrySession(const TelemetryConfig& config);

  /** Stop the tick thread, flush pending telemetry, and uninstall the active session. */
  ~TelemetrySession() noexcept;

  TelemetrySession(const TelemetrySession&) = delete;
  TelemetrySession& operator=(const TelemetrySession&) = delete;
  TelemetrySession(TelemetrySession&&) noexcept;
  TelemetrySession& operator=(TelemetrySession&&) noexcept;

  /** Return whether this session initialized an active OTLP exporter. */
  bool is_active() const noexcept;

  /** Trigger a synchronous drain of pending spans, metrics, and logs. */
  bool flush() noexcept;

  /** Stop the tick thread, drain buffered telemetry, and uninstall the session. */
  void shutdown() noexcept;

private:
  struct State;
  std::shared_ptr<State> state_;
};

/** Return the canonical span name for ``operation``. */
std::string_view operation_name(OperationId operation) noexcept;

/** Return the canonical metric name for ``metric``. */
std::string_view metric_name(MetricId metric) noexcept;

}  // namespace beatglass::telemetry
