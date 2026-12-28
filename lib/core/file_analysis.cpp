#include "beatglass/core/file_analysis.hpp"
#include "beatglass/capture/file_reader.hpp"
#include "beatglass/core/causal_replay.hpp"
#include "beatglass/core/telemetry.hpp"
#include "beatglass/core/channel_reduction.hpp"
#include "beatglass/core/visualization.hpp"
#include "beat_tracker.hpp"
#include <algorithm>
#include <cmath>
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

TrackAnalysisResult analyze_music_file(const std::filesystem::path& path,
                                       const MusicAnalysisProgress& progress,
                                       std::stop_token cancel) {
  FileReader file(path, 1);
  const auto metadata = file.metadata();
  constexpr std::size_t kChunkFrames = 2048;
  constexpr std::size_t kWaveformBuckets = 128;

  std::vector<float> interleaved(kChunkFrames * std::max<std::uint32_t>(1, metadata.channels));
  std::vector<float> mono;

  std::unique_ptr<MusicalIntelligenceEngine> engine;
  if (metadata.sample_rate >= 8000 && metadata.sample_rate <= 192000) {
    engine = std::make_unique<MusicalIntelligenceEngine>(metadata.sample_rate, true);
  }

  // Streaming waveform bucket accumulator so even long tracks use O(1) memory.
  const std::uint64_t estimated_total = std::max<std::uint64_t>(1, metadata.frames);
  std::vector<WaveformBucket> buckets(kWaveformBuckets, {1.0f, -1.0f});
  std::vector<bool> bucket_seen(kWaveformBuckets, false);

  // Compute one representative spectrum frame near the loudest section.
  VisualizationProcessor vis([](void*) noexcept {}, nullptr);
  std::vector<float> best_spectrum;
  float best_spectrum_energy = -1.0f;

  std::uint64_t total_decoded = 0;
  while (true) {
    const auto read = file.read(interleaved, cancel);
    if (read.status == FileReadStatus::end) break;
    if (read.status == FileReadStatus::cancelled) {
      throw std::runtime_error("Music analysis cancelled");
    }
    if (read.status != FileReadStatus::data || read.block.format.channels == 0) {
      throw std::runtime_error("Invalid decoded PCM block");
    }
    const std::size_t frames = read.block.samples.size() / read.block.format.channels;
    mono.resize(frames);
    if (!reduce_loudest_channel(read.block.samples, read.block.format.channels, mono)) {
      throw std::runtime_error("Non-finite audio samples encountered");
    }

    if (engine) {
      engine->process(mono, read.block.epoch, read.block.first_frame, read.block.discontinuity);
    }

    for (std::size_t i = 0; i < frames; ++i) {
      const float s = std::clamp(mono[i], -1.0f, 1.0f);
      const std::uint64_t fpos = read.block.first_frame + i;
      const std::size_t b = std::min<std::size_t>(
          kWaveformBuckets - 1,
          static_cast<std::size_t>((fpos * kWaveformBuckets) / std::max<std::uint64_t>(estimated_total, fpos + 1)));
      if (!bucket_seen[b]) {
        buckets[b] = {s, s};
        bucket_seen[b] = true;
      } else {
        buckets[b].minimum = std::min(buckets[b].minimum, s);
        buckets[b].maximum = std::max(buckets[b].maximum, s);
      }
      mono[i] = s;
    }

    try {
      if (auto vf = vis.process(read.block.epoch, read.block.first_frame,
                                read.block.format.sample_rate, mono, read.block.discontinuity)) {
        float energy = 0.0f;
        for (float m : vf->magnitude) energy += m * m;
        if (energy > best_spectrum_energy) {
          best_spectrum_energy = energy;
          best_spectrum.assign(vf->magnitude.begin(), vf->magnitude.end());
        }
      }
    } catch (...) {
      vis.reset();
    }

    total_decoded += frames;
    if (progress) progress(total_decoded, metadata.frames);
  }

  for (std::size_t b = 0; b < kWaveformBuckets; ++b) {
    if (!bucket_seen[b]) buckets[b] = {0.0f, 0.0f};
  }

  if (engine) {
    return engine->finalize_track(metadata.format, metadata.channels, total_decoded,
                                  std::move(buckets), std::move(best_spectrum));
  }

  // Low-sample-rate (< 12 kHz) or extreme-rate input: tonal HPCP analysis is unsupported,
  // but supported tempo & beat tracking must still be preserved rather than dropped.
  TrackAnalysisResult fallback;
  fallback.format = metadata.format;
  fallback.sample_rate = metadata.sample_rate;
  fallback.channels = metadata.channels;
  fallback.total_frames = total_decoded;
  fallback.duration_seconds = metadata.sample_rate > 0
      ? static_cast<double>(total_decoded) / static_cast<double>(metadata.sample_rate) : 0.0;
  fallback.waveform = std::move(buckets);
  fallback.spectrum = std::move(best_spectrum);
  fallback.track_key.uncertainty = UncertaintyLevel::unknown;
  try {
    std::vector<std::uint64_t> beats;
    const auto tempo = replay_file(
        path, {},
        [&beats](const ReplayBeat& b) {
          if (beats.size() < 65536) beats.push_back(b.frame);
        },
        cancel);
    if (tempo.bpm && std::isfinite(*tempo.bpm) && *tempo.bpm > 0.0f) {
      fallback.bpm = *tempo.bpm;
      fallback.tempo_uncertainty =
          beats.size() >= 8 ? UncertaintyLevel::confident : UncertaintyLevel::provisional;
    }
    fallback.beat_frames = std::move(beats);
  } catch (...) {
    // Preserve decoded metadata & waveform if tempo tracker does not support this rate.
  }
  return fallback;
}
}
