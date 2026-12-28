#include "beatglass/core/telemetry.hpp"

#include <array>
#include <cstring>
#include <utility>

#if defined(BEATGLASS_HAS_TELEMETRY)
#include <gotel/gotel.hpp>
#endif

namespace beatglass::telemetry {
namespace {

struct OperationSpec {
  const char* name;
  bool realtime;
};

constexpr std::array<OperationSpec, static_cast<std::size_t>(OperationId::count)> kOperationSpecs{{
    {"beatglass.cli.run", false},
    {"beatglass.desktop.startup", false},
    {"beatglass.library.admit", false},
    {"beatglass.library.analysis", false},
    {"beatglass.library.fingerprint", false},
    {"beatglass.library.publish", false},
    {"beatglass.library.catalog_scan", false},
    {"beatglass.library.storage_open", false},
    {"beatglass.dsp.file_analyze", false},
    {"beatglass.dsp.file_read", false},
    {"beatglass.dsp.music_replay", false},
    {"beatglass.dsp.waveform_extract", false},
    {"beatglass.viz.render", true},
    {"beatglass.capture.connect", false},
    {"beatglass.capture.discontinuity", false},
    {"beatglass.tracking.reacquire", false},
    {"beatglass.playback.command", false},
    {"beatglass.overlay.update", true},
    {"beatglass.watchdog.deadlock", false},
}};

constexpr std::array<const char*, static_cast<std::size_t>(MetricId::count)> kMetricNames{{
    "beatglass.capture.dropped_frames",
    "beatglass.capture.queue_depth",
    "beatglass.capture.discontinuities",
    "beatglass.tracking.acquisition_ms",
    "beatglass.library.queue_depth",
    "beatglass.library.queue_capacity",
    "beatglass.library.cache.hits",
    "beatglass.library.cache.misses",
    "beatglass.library.publish.conflicts",
    "beatglass.library.retryable_runs",
    "beatglass.dsp.realtime_factor",
    "beatglass.viz.frame_duration_ms",
    "beatglass.playback.underruns",
    "beatglass.process.rss_bytes",
    "beatglass.watchdog.blocked_threads",
}};

#if defined(BEATGLASS_HAS_TELEMETRY)

constexpr double kAcquisitionMsBounds[] = {50.0, 100.0, 250.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0};
constexpr double kRtfBounds[] = {0.01, 0.02, 0.05, 0.1, 0.25, 0.5, 1.0, 2.0};
constexpr double kVizFrameMsBounds[] = {0.5, 1.0, 2.0, 4.0, 8.0, 12.0, 16.6, 33.3, 50.0};

const std::array<gotel_operation_t, static_cast<std::size_t>(OperationId::count)> kGotelOperations = [] {
  std::array<gotel_operation_t, static_cast<std::size_t>(OperationId::count)> out{};
  for (std::size_t i = 0; i < kOperationSpecs.size(); ++i) {
    out[i] = {kOperationSpecs[i].name, kOperationSpecs[i].realtime};
  }
  return out;
}();

const std::array<gotel_metric_t, static_cast<std::size_t>(MetricId::count)> kGotelMetrics{{
    {kMetricNames[0], "{frame}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[1], "{block}", OTLP_METRIC_GAUGE, nullptr, 0},
    {kMetricNames[2], "{event}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[3], "ms", OTLP_METRIC_HISTOGRAM, kAcquisitionMsBounds, std::size(kAcquisitionMsBounds)},
    {kMetricNames[4], "{job}", OTLP_METRIC_GAUGE, nullptr, 0},
    {kMetricNames[5], "{job}", OTLP_METRIC_GAUGE, nullptr, 0},
    {kMetricNames[6], "{hit}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[7], "{miss}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[8], "{conflict}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[9], "{run}", OTLP_METRIC_GAUGE, nullptr, 0},
    {kMetricNames[10], "1", OTLP_METRIC_HISTOGRAM, kRtfBounds, std::size(kRtfBounds)},
    {kMetricNames[11], "ms", OTLP_METRIC_HISTOGRAM, kVizFrameMsBounds, std::size(kVizFrameMsBounds)},
    {kMetricNames[12], "{event}", OTLP_METRIC_COUNTER, nullptr, 0},
    {kMetricNames[13], "By", OTLP_METRIC_GAUGE, nullptr, 0},
    {kMetricNames[14], "{thread}", OTLP_METRIC_GAUGE, nullptr, 0},
}};

gotel::context to_gotel_context(const TraceContext& ctx) noexcept {
  gotel_context_t raw{};
  std::memcpy(raw.trace_id, ctx.trace_id.data(), sizeof(raw.trace_id));
  std::memcpy(raw.span_id, ctx.span_id.data(), sizeof(raw.span_id));
  raw.valid = ctx.valid;
  raw.sampled = ctx.sampled;
  raw.realtime = ctx.realtime;
  return gotel::context{raw};
}

TraceContext from_gotel_context(const gotel::context& ctx) noexcept {
  TraceContext out{};
  const auto& raw = ctx.native();
  std::memcpy(out.trace_id.data(), raw.trace_id, sizeof(raw.trace_id));
  std::memcpy(out.span_id.data(), raw.span_id, sizeof(raw.span_id));
  out.valid = raw.valid;
  out.sampled = raw.sampled;
  out.realtime = raw.realtime;
  return out;
}

#endif  // BEATGLASS_HAS_TELEMETRY

}  // namespace

struct TelemetrySession::State {
#if defined(BEATGLASS_HAS_TELEMETRY)
  bool (*watchdog_fn)(void*, WatchdogObservation*){nullptr};
  void* watchdog_ctx{nullptr};
  std::unique_ptr<gotel::session> session;

  static bool watchdog_bridge(void* ctx, gotel_watchdog_snapshot_t* out) noexcept {
    auto* self = static_cast<State*>(ctx);
    if (!self || !self->watchdog_fn || !out) return false;
    WatchdogObservation obs{};
    if (!self->watchdog_fn(self->watchdog_ctx, &obs)) return false;
    out->blocked_threads = obs.blocked_threads;
    out->wait_ns = obs.wait_ns;
    out->limited = obs.limited;
    out->parent = to_gotel_context(obs.parent).native();
    return true;
  }
#endif
};

struct SpanScope::Impl {
#if defined(BEATGLASS_HAS_TELEMETRY)
  gotel::scope scope;
#endif
};

bool compiled_in() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return true;
#else
  return false;
#endif
}

bool active() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return gotel::session_active();
#else
  return false;
#endif
}

TraceContext current_context() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return from_gotel_context(gotel::current_context());
#else
  return {};
#endif
}

void record_metric(MetricId metric, double value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  const auto index = static_cast<std::size_t>(metric);
  if (index >= static_cast<std::size_t>(MetricId::count)) return;
  gotel::record_metric(index, value);
#else
  (void)metric;
  (void)value;
#endif
}

void log(LogSeverity severity, std::string_view body, const char* file, int line, const char* function) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  gotel::log(static_cast<otlp_severity_t>(severity), body, file, line, function);
#else
  (void)severity;
  (void)body;
  (void)file;
  (void)line;
  (void)function;
#endif
}

SpanScope::SpanScope(OperationId operation, const TraceContext* parent) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  const auto index = static_cast<std::size_t>(operation);
  if (index >= static_cast<std::size_t>(OperationId::count) || !gotel::session_active()) return;
  try {
    const auto parent_ctx = parent ? to_gotel_context(*parent) : gotel::context{};
    auto scope = gotel::start_span(index, parent ? &parent_ctx : nullptr);
    if (scope.active()) {
      impl_ = std::make_unique<Impl>(Impl{std::move(scope)});
    }
  } catch (...) {
  }
#else
  (void)operation;
  (void)parent;
#endif
}

SpanScope SpanScope::retained(OperationId operation, const TraceContext* parent) noexcept {
  SpanScope out;
#if defined(BEATGLASS_HAS_TELEMETRY)
  const auto index = static_cast<std::size_t>(operation);
  if (index >= static_cast<std::size_t>(OperationId::count) || !gotel::session_active()) return out;
  try {
    const auto parent_ctx = parent ? to_gotel_context(*parent) : gotel::context{};
    auto scope = gotel::start_retained_span(index, parent ? &parent_ctx : nullptr);
    if (scope.active()) {
      out.impl_ = std::make_unique<Impl>(Impl{std::move(scope)});
    }
  } catch (...) {
  }
#else
  (void)operation;
  (void)parent;
#endif
  return out;
}

SpanScope::SpanScope() noexcept = default;
SpanScope::~SpanScope() noexcept = default;
SpanScope::SpanScope(SpanScope&& other) noexcept = default;
SpanScope& SpanScope::operator=(SpanScope&& other) noexcept = default;

bool SpanScope::is_active() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return impl_ && impl_->scope.active();
#else
  return false;
#endif
}

TraceContext SpanScope::context() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return impl_ && impl_->scope.active() ? from_gotel_context(impl_->scope.span_context()) : TraceContext{};
#else
  return {};
#endif
}

std::uint64_t SpanScope::elapsed_ns() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return impl_ ? impl_->scope.elapsed_ns() : 0;
#else
  return 0;
#endif
}

double SpanScope::elapsed_ms() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return impl_ ? impl_->scope.elapsed_ms() : 0.0;
#else
  return 0.0;
#endif
}

double SpanScope::elapsed_s() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return impl_ ? impl_->scope.elapsed_s() : 0.0;
#else
  return 0.0;
#endif
}

void SpanScope::set_attribute(std::string_view key, std::string_view value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.set(key, value);
#else
  (void)key;
  (void)value;
#endif
}

void SpanScope::set_attribute(std::string_view key, const char* value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.set(key, value);
#else
  (void)key;
  (void)value;
#endif
}

void SpanScope::set_attribute(std::string_view key, std::int64_t value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.set(key, value);
#else
  (void)key;
  (void)value;
#endif
}

void SpanScope::set_attribute(std::string_view key, double value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.set(key, value);
#else
  (void)key;
  (void)value;
#endif
}

void SpanScope::set_attribute(std::string_view key, bool value) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.set(key, value);
#else
  (void)key;
  (void)value;
#endif
}

void SpanScope::set_outcome(Outcome outcome, std::string_view error_type) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.outcome(static_cast<gotel_outcome_t>(outcome), error_type);
#else
  (void)outcome;
  (void)error_type;
#endif
}

void SpanScope::set_error(std::string_view error_type, std::string_view message) noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) impl_->scope.fail(error_type, message);
#else
  (void)error_type;
  (void)message;
#endif
}

void SpanScope::end() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) {
    impl_->scope.end();
    impl_.reset();
  }
#endif
}

void SpanScope::cancel() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (impl_) {
    impl_->scope.cancel();
    impl_.reset();
  }
#endif
}

TelemetrySession::TelemetrySession(const TelemetryConfig& config) {
#if defined(BEATGLASS_HAS_TELEMETRY)
  static const gotel_command_rule_t kCommandRules[] = {
      {"--database", GOTEL_COMMAND_VALUE_REQUIRED, GOTEL_COMMAND_REDACT},
  };
  auto state = std::make_shared<State>();
  state->watchdog_fn = config.watchdog_snapshot;
  state->watchdog_ctx = config.watchdog_context;

  gotel::session_config gcfg;
  gcfg.service_name = config.service_name.empty() ? "beatglass" : config.service_name;
  gcfg.service_version = config.service_version.empty() ? "0.1.0" : config.service_version;
  gcfg.application_name = "beatglass";
  gcfg.command_name = config.command_name;
  gcfg.default_endpoint = config.default_endpoint.empty() ? "http://127.0.0.1:28085" : config.default_endpoint;
  gcfg.enable_env_var = "BEATGLASS_OTEL";
  gcfg.operations = kGotelOperations.data();
  gcfg.operation_count = kGotelOperations.size();
  gcfg.metrics = kGotelMetrics.data();
  gcfg.metric_count = kGotelMetrics.size();
  gcfg.argc = config.argc;
  gcfg.argv = config.argv;
  gcfg.redact_command_args = config.redact_command_args;
  gcfg.command_rules = kCommandRules;
  gcfg.command_rule_count = std::size(kCommandRules);
  gcfg.enable_default_endpoint = config.enable_default_endpoint;
  gcfg.realtime_sample_rate = config.realtime_sample_rate;
  gcfg.realtime_max_per_second = config.realtime_max_per_second;
  gcfg.metrics_interval_ms = config.metrics_interval_ms;
  gcfg.tick_interval_ms = config.tick_interval_ms;
  gcfg.rss_metric_index = static_cast<std::size_t>(MetricId::process_rss_bytes);
  if (config.watchdog_snapshot) {
    gcfg.watchdog.snapshot = &State::watchdog_bridge;
    gcfg.watchdog.context = state.get();
    gcfg.watchdog.operation = static_cast<std::size_t>(OperationId::watchdog_deadlock);
    gcfg.watchdog.metric = static_cast<std::size_t>(MetricId::watchdog_blocked_threads);
  }

  state->session = std::make_unique<gotel::session>(gcfg);
  if (state->session->is_active()) {
    state_ = std::move(state);
  }
#else
  (void)config;
#endif
}

TelemetrySession::~TelemetrySession() noexcept { shutdown(); }
TelemetrySession::TelemetrySession(TelemetrySession&&) noexcept = default;
TelemetrySession& TelemetrySession::operator=(TelemetrySession&&) noexcept = default;

bool TelemetrySession::is_active() const noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return state_ && state_->session && state_->session->is_active();
#else
  return false;
#endif
}

bool TelemetrySession::flush() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  return state_ && state_->session && state_->session->flush();
#else
  return false;
#endif
}

void TelemetrySession::shutdown() noexcept {
#if defined(BEATGLASS_HAS_TELEMETRY)
  if (state_ && state_->session) {
    state_->session->shutdown();
  }
  state_.reset();
#endif
}

std::string_view operation_name(OperationId operation) noexcept {
  const auto index = static_cast<std::size_t>(operation);
  if (index >= kOperationSpecs.size()) return {};
  return kOperationSpecs[index].name;
}

std::string_view metric_name(MetricId metric) noexcept {
  const auto index = static_cast<std::size_t>(metric);
  if (index >= kMetricNames.size()) return {};
  return kMetricNames[index];
}

}  // namespace beatglass::telemetry
