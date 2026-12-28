#include "beatglass/library/file_analysis_operation.hpp"
#include "beatglass/capture/file_reader.hpp"
#include "beatglass/core/channel_reduction.hpp"
#include "beatglass/core/file_analysis.hpp"
#include "beatglass/core/musical_intelligence.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#include "beatglass/core/visualization.hpp"
#include <algorithm>
#include <array>
#include <memory>
#include <sstream>
#include <vector>

namespace beatglass::library {
AnalysisOperation make_file_decode_operation(std::filesystem::path path, AnalysisIdentity identity, std::string decoder_snapshot) {
  AnalysisOperation op;
  op.source.path = path;
  op.source.content_hash = identity.content_hash;
  op.identity = std::move(identity);
  op.decoder_snapshot = std::move(decoder_snapshot);
  op.verify = [path](std::stop_token stop) {
    if (stop.stop_requested()) return FileVerificationResult{FileVerificationOutcome::cancelled};
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec) return FileVerificationResult{FileVerificationOutcome::unverifiable, "source file is unavailable"};
    return FileVerificationResult{FileVerificationOutcome::match};
  };
  op.decode = [path](std::stop_token stop, const auto& progress) {
    FileReader reader(path);
    const auto meta = reader.metadata();
    constexpr std::size_t kWaveformBuckets = 128;
    std::array<float, 4096> buffer{};
    std::vector<float> mono;
    std::unique_ptr<MusicalIntelligenceEngine> engine;
    if (meta.sample_rate >= 8000 && meta.sample_rate <= 192000) {
      engine = std::make_unique<MusicalIntelligenceEngine>(meta.sample_rate, true);
    }

    const std::uint64_t estimated_total = std::max<std::uint64_t>(1, meta.frames);
    std::vector<WaveformBucket> buckets(kWaveformBuckets, {1.0f, -1.0f});
    std::vector<bool> bucket_seen(kWaveformBuckets, false);
    VisualizationProcessor vis([](void*) noexcept {}, nullptr);
    std::vector<float> best_spectrum;
    float best_spectrum_energy = -1.0f;

    std::uint64_t frames = 0;
    for (;;) {
      auto read = reader.read(buffer, stop);
      if (read.status == FileReadStatus::end) break;
      if (read.status == FileReadStatus::cancelled) return std::string{};
      if (read.block.format.channels == 0) return std::string{};
      const std::size_t block_frames = read.block.samples.size() / read.block.format.channels;
      mono.resize(block_frames);
      if (!reduce_loudest_channel(read.block.samples, read.block.format.channels, mono)) {
        return std::string{};
      }
      if (engine) {
        engine->process(mono, read.block.epoch, read.block.first_frame, read.block.discontinuity);
      }
      for (std::size_t i = 0; i < block_frames; ++i) {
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
      frames += block_frames;
      progress(frames);
    }

    for (std::size_t b = 0; b < kWaveformBuckets; ++b) {
      if (!bucket_seen[b]) buckets[b] = {0.0f, 0.0f};
    }

    if (engine) {
      const auto track = engine->finalize_track(meta.format, meta.channels, frames,
                                                std::move(buckets), std::move(best_spectrum));
      return serialize_track_analysis_json(track);
    }
    if (meta.sample_rate > 0 && frames > 0) {
      try {
        TrackAnalysisResult fallback;
        fallback.format = meta.format;
        fallback.sample_rate = meta.sample_rate;
        fallback.channels = meta.channels;
        fallback.total_frames = frames;
        fallback.duration_seconds = static_cast<double>(frames) / static_cast<double>(meta.sample_rate);
        fallback.waveform = std::move(buckets);
        fallback.spectrum = std::move(best_spectrum);
        fallback.track_key.uncertainty = UncertaintyLevel::unknown;
        std::vector<std::uint64_t> beats;
        const auto tempo = replay_file(
            path, {},
            [&beats](const ReplayBeat& b) {
              if (beats.size() < 65536) beats.push_back(b.frame);
            },
            stop);
        if (tempo.bpm && std::isfinite(*tempo.bpm) && *tempo.bpm > 0.0f) {
          fallback.bpm = *tempo.bpm;
          fallback.tempo_uncertainty =
              beats.size() >= 8 ? UncertaintyLevel::confident : UncertaintyLevel::provisional;
          fallback.beat_frames = std::move(beats);
          return serialize_track_analysis_json(fallback);
        }
      } catch (...) {}
    }
    std::ostringstream out;
    out << "decoded_frames=" << frames;
    return out.str();
  };
  return op;
}
}
