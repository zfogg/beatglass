#include <catch2/catch_test_macros.hpp>

#include "beatglass/core/telemetry.hpp"
#include "beatglass/core/visualization.hpp"
#include "beatglass/core/waveform_cache.hpp"
#include "beatglass/library/detail/job_executor.hpp"

#include <atomic>
#include <cstdlib>
#include <string_view>
#include <thread>
#include <vector>

TEST_CASE("telemetry catalog names are non-empty and canonical", "[telemetry]") {
  using namespace beatglass::telemetry;
  for (std::size_t i = 0; i < static_cast<std::size_t>(OperationId::count); ++i) {
    const auto name = operation_name(static_cast<OperationId>(i));
    REQUIRE(!name.empty());
    REQUIRE(name.starts_with("beatglass."));
  }
  REQUIRE(operation_name(OperationId::count).empty());

  for (std::size_t i = 0; i < static_cast<std::size_t>(MetricId::count); ++i) {
    const auto name = metric_name(static_cast<MetricId>(i));
    REQUIRE(!name.empty());
    REQUIRE(name.starts_with("beatglass."));
  }
  REQUIRE(metric_name(MetricId::count).empty());
}

TEST_CASE("telemetry APIs are safe no-ops when no session is active", "[telemetry]") {
  using namespace beatglass::telemetry;
  REQUIRE_FALSE(active());
  REQUIRE_FALSE(current_context().valid);

  SpanScope span(OperationId::dsp_file_analyze);
  REQUIRE_FALSE(span.is_active());
  REQUIRE_FALSE(span.context().valid);
  span.set_attribute("beatglass.audio.format", "WAV");
  span.set_attribute("beatglass.audio.format_sv", std::string_view("FLAC"));
  span.set_attribute("beatglass.audio.sample_rate", std::int64_t{44100});
  span.set_attribute("beatglass.tempo.bpm", 128.0);
  span.set_attribute("beatglass.cache.hit", true);
  span.set_attribute("beatglass.null", static_cast<const char*>(nullptr));
  span.set_outcome(Outcome::cancelled);
  span.set_error("test.error", "no-op error");
  span.cancel();
  span.end();

  auto retained = SpanScope::retained(OperationId::capture_discontinuity);
  REQUIRE_FALSE(retained.is_active());

  record_metric(MetricId::capture_dropped_frames, 1.0);
  record_metric(MetricId::count, 1.0);
  log(LogSeverity::info, "no-op log message");
}

TEST_CASE("telemetry session respects inactive default and active lifecycle", "[telemetry]") {
  using namespace beatglass::telemetry;

  // Without endpoint env vars or enable_default_endpoint, session remains inactive.
  if (std::getenv("OTEL_EXPORTER_OTLP_ENDPOINT") == nullptr && std::getenv("BEATGLASS_OTEL") == nullptr) {
    TelemetryConfig disabled_cfg;
    disabled_cfg.service_name = "beatglass-unit-disabled";
    TelemetrySession disabled(disabled_cfg);
    REQUIRE_FALSE(disabled.is_active());
    REQUIRE_FALSE(active());
  }

  const char* fake_argv[] = {"beatglass-tests", "--database", "/secret/user/library.sqlite", "/secret/song.wav"};
  TelemetryConfig cfg;
  cfg.service_name = "beatglass-unit-test";
  cfg.command_name = "beatglass-tests";
  cfg.default_endpoint = "http://127.0.0.1:1";
  cfg.enable_default_endpoint = true;
  cfg.argc = 4;
  cfg.argv = fake_argv;
  cfg.tick_interval_ms = 25;

  TelemetrySession session(cfg);
  if (compiled_in()) {
    REQUIRE(session.is_active());
    REQUIRE(active());

    SpanScope root(OperationId::cli_run);
    REQUIRE(root.is_active());
    const auto ctx = root.context();
    REQUIRE(ctx.valid);
    REQUIRE(current_context().valid);

    root.set_attribute("beatglass.audio.format", "WAV");
    root.set_attribute("beatglass.tempo.bpm", 124.5);
    root.set_attribute("beatglass.cache.hit", false);
    REQUIRE(root.elapsed_ns() >= 0);
    REQUIRE(root.elapsed_ms() >= 0.0);
    REQUIRE(root.elapsed_s() >= 0.0);
    record_metric(MetricId::library_cache_misses, 1.0);
    log(LogSeverity::info, "unit test correlated log", __FILE__, __LINE__, __func__);

    // Exercise instrumented components under an active span.
    std::atomic<int> invalidated{0};
    beatglass::VisualizationProcessor viz([](void* p) noexcept { static_cast<std::atomic<int>*>(p)->fetch_add(1); },
                                          &invalidated);
    std::vector<float> pcm(beatglass::VisualizationFrame::window_size, 0.25f);
    auto frame = viz.process(1, 0, 44100, pcm, false);
    REQUIRE(frame.has_value());

    beatglass::WaveformCache cache(2);
    const auto& env = cache.get("track-1", 1, 16, pcm);
    REQUIRE(env.size() == 16);

    beatglass::library_detail::JobExecutor exec(2);
    std::atomic<bool> ran{false};
    auto handle = exec.submit_tracked(1, [&](std::stop_token, const auto&) {
      ran.store(true, std::memory_order_release);
      return beatglass::library_detail::TrackedState::completed;
    });
    REQUIRE(handle != nullptr);
    while (handle->state() == beatglass::library_detail::TrackedState::queued ||
           handle->state() == beatglass::library_detail::TrackedState::running) {
      std::this_thread::yield();
    }
    exec.shutdown();
    REQUIRE(ran.load(std::memory_order_acquire));

    root.end();
    REQUIRE_FALSE(root.is_active());
    session.shutdown();
    REQUIRE_FALSE(session.is_active());
    REQUIRE_FALSE(active());
  } else {
    REQUIRE_FALSE(session.is_active());
    REQUIRE_FALSE(active());
  }
}
