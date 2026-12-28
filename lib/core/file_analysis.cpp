#include "beatglass/core/file_analysis.hpp"
#include "beatglass/capture/file_reader.hpp"
#include "beatglass/core/causal_replay.hpp"
#include "beatglass/core/telemetry.hpp"
#include "beat_tracker.hpp"
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
namespace beatglass {
FileMetadata read_metadata(const std::filesystem::path& path) {
  telemetry::SpanScope span(telemetry::OperationId::dsp_file_read);
  FileReader file(path, 1);
  const auto meta = file.metadata();
  span.set_attribute("beatglass.audio.format", meta.format);
  span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(meta.sample_rate));
  span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(meta.channels));
  span.set_attribute("beatglass.audio.frames", static_cast<std::int64_t>(meta.frames));
  return meta;
}
TempoResult replay_file(const std::filesystem::path& path, const ReplayObserver& observer,
                        const ReplayBeatObserver& beat_observer, std::stop_token cancel) {
  telemetry::SpanScope span(telemetry::OperationId::dsp_file_analyze);
  span.set_attribute("beatglass.analysis.replay", static_cast<bool>(observer) || static_cast<bool>(beat_observer));
  try {
    FileReader file(path, 1); constexpr std::size_t hop = 512;
    const auto metadata = file.metadata();
    const double audio_duration_s = metadata.sample_rate
        ? static_cast<double>(metadata.frames) / static_cast<double>(metadata.sample_rate) : 0.0;
    span.set_attribute("beatglass.audio.format", metadata.format);
    span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(metadata.sample_rate));
    span.set_attribute("beatglass.audio.channels", static_cast<std::int64_t>(metadata.channels));
    span.set_attribute("beatglass.audio.duration_s", audio_duration_s);
    CausalTempoReplay replay;
    std::unique_ptr<detail::BeatTracker> beats;
    std::vector<float> pcm(hop * metadata.channels);
    TempoResult result{metadata, std::nullopt, 0};
    while (true) {
      const auto read = file.read(pcm, cancel);
      if (read.status == FileReadStatus::end) break;
      if (read.status == FileReadStatus::cancelled) {
        span.set_outcome(telemetry::Outcome::cancelled);
        return result;
      }
      if (read.status != FileReadStatus::data) throw std::runtime_error("Unexpected cancelled file read");
      if (beat_observer && !beats) beats = std::make_unique<detail::BeatTracker>(read.block.format.sample_rate);
      const auto state = replay.process(read.block, [&](const CausalMonoHop& hop, TrackingState) {
        if (beats) beats->process(hop.samples, hop.epoch, hop.first_frame,
          [&](const detail::BeatEvent& event) { beat_observer({event.epoch, event.frame, event.observed_through}); }, hop.reset);
      });
      if (state.beats > std::numeric_limits<unsigned>::max()) throw std::overflow_error("Beat count overflow");
      result.state = state.state; result.beats = static_cast<unsigned>(state.beats); result.bpm = state.bpm;
      if (observer) observer(state.observed_through, result);
    }
    const double elapsed_s = span.elapsed_s();
    span.set_attribute("beatglass.tempo.beats", static_cast<std::int64_t>(result.beats));
    if (result.bpm) span.set_attribute("beatglass.tempo.bpm", static_cast<double>(*result.bpm));
    if (audio_duration_s > 0.0 && elapsed_s > 0.0) {
      const double rtf = elapsed_s / audio_duration_s;
      span.set_attribute("beatglass.audio.rtf", rtf);
      telemetry::record_metric(telemetry::MetricId::dsp_realtime_factor, rtf);
    }
    return result;
  } catch (const std::exception& e) {
    span.set_error("dsp.file_analyze.failed", e.what());
    throw;
  }
}
TempoResult analyze_file(const std::filesystem::path& path, std::stop_token cancel) {
  return replay_file(path, {}, {}, cancel);
}
}
