#include "beatglass/core/telemetry.hpp"
#include "beatglass/core/visualization.hpp"
#include "beatglass/core/waveform_cache.hpp"
#include "beatglass/library/detail/job_executor.hpp"
#include "beatglass/library/detail/sqlite_cache.hpp"
#include "beatglass/library/storage_owner.hpp"

#include <atomic>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char** argv) {
  using namespace beatglass::telemetry;

  TelemetryConfig cfg;
  cfg.service_name = "beatglass";
  cfg.service_version = "0.1.0";
  cfg.command_name = "beatglass-probe";
  cfg.enable_default_endpoint = true;
  cfg.argc = argc;
  cfg.argv = argv;
  cfg.realtime_sample_rate = 1.0;
  cfg.realtime_max_per_second = 100;
  cfg.metrics_interval_ms = 50;
  cfg.tick_interval_ms = 20;

  TelemetrySession session(cfg);
  if (!session.is_active()) {
    std::cerr << "telemetry session failed to activate\n";
    return 1;
  }

  {
    SpanScope root(OperationId::cli_run);
    root.set_attribute("beatglass.cli.replay", true);
    root.set_attribute("beatglass.cli.json", true);
    root.set_attribute("beatglass.audio.format", "WAV");
    root.set_attribute("beatglass.tempo.bpm", 128.0);
    root.set_attribute("beatglass.audio.rtf", 0.042);
    root.set_attribute("beatglass.cache.hit", true);
    log(LogSeverity::info, "beatglass telemetry probe started", __FILE__, __LINE__, __func__);

    // Exercise SQLite named queries, cache miss -> publish -> cache hit.
    const auto db_path = std::filesystem::temp_directory_path() / "beatglass_telemetry_probe.sqlite";
    std::error_code ec;
    std::filesystem::remove(db_path, ec);
    {
      beatglass::library::StorageOwner owner;
      beatglass::library::StorageConfig scfg;
      scfg.database_path = db_path;
      std::string diag;
      if (!owner.open(scfg, &diag) || !owner.cache()) {
        std::cerr << "storage open failed: " << diag << "\n";
        return 2;
      }
      auto& cache = *owner.cache();
      beatglass::library_detail::CacheKey key{"sha256:probe", "beatglass-v1", "default", "offline"};
      std::string cached;
      (void)cache.find(key, cached);  // miss
      cache.begin("run-probe-1", key, "/redacted/probe.wav", "wav-v1");
      (void)cache.publish("run-probe-1", key, "{\"bpm\":128.0}", {}, [] { return true; });
      (void)cache.find(key, cached);  // hit
      (void)cache.retryable_runs(16);
      cache.put_entry({"/redacted/probe.wav", "probe.wav", "WAV", "sha256:probe", 1024, 1});
      (void)cache.entries({"probe", 0, 16});
    }
    std::filesystem::remove(db_path, ec);

    // Exercise JobExecutor cross-thread trace propagation.
    {
      beatglass::library_detail::JobExecutor executor(4);
      auto handle = executor.submit_tracked(10, [](std::stop_token, const auto&) {
        record_metric(MetricId::dsp_realtime_factor, 0.042);
        return beatglass::library_detail::TrackedState::completed;
      });
      while (handle && (handle->state() == beatglass::library_detail::TrackedState::queued ||
                        handle->state() == beatglass::library_detail::TrackedState::running)) {
        std::this_thread::yield();
      }
      executor.shutdown();
      if (!handle || handle->state() != beatglass::library_detail::TrackedState::completed) {
        std::cerr << "job executor task failed\n";
        return 3;
      }
    }

    // Exercise KFR visualization + waveform extraction.
    {
      std::atomic<int> inv{0};
      beatglass::VisualizationProcessor viz(
          [](void* p) noexcept { static_cast<std::atomic<int>*>(p)->fetch_add(1); }, &inv);
      std::vector<float> pcm(beatglass::VisualizationFrame::window_size, 0.25f);
      (void)viz.process(1, 0, 44100, pcm, false);
      beatglass::WaveformCache wf(2);
      (void)wf.get("probe-track", 1, 32, pcm);
    }

    // Exercise capture/tracking consumer-side metrics.
    record_metric(MetricId::capture_queue_depth, 2.0);
    record_metric(MetricId::tracking_acquisition_ms, 320.0);
    {
      SpanScope acq(OperationId::tracking_reacquire);
      acq.set_attribute("beatglass.tracking.acquisition_ms", 320.0);
      acq.set_attribute("beatglass.tempo.bpm", 128.0);
      acq.set_attribute("beatglass.tracking.state", "tracking");
    }
  }

  session.flush();
  session.shutdown();
  return 0;
}
