#include "beatglass/core/music_replay.hpp"
#include "beatglass/capture/file_reader.hpp"
#include "beatglass/core/telemetry.hpp"
#include "beatglass/library/detail/file_fingerprint.hpp"
#include <vector>
namespace beatglass {
CausalMusicState replay_music_file(const std::filesystem::path& path, std::uint64_t epoch,
                                  const CausalMusicReplay::BeatObserver& observer, std::stop_token cancel,
                                  const CausalMusicReplay::TonalObserver& tonal_observer,
                                  const CausalMusicReplay::StateObserver& state_observer) {
  telemetry::SpanScope span(telemetry::OperationId::dsp_music_replay);
  if (!epoch) { span.set_error("music_replay.invalid_epoch", "Zero epoch"); throw std::invalid_argument("Music replay requires a nonzero epoch"); }
  if (cancel.stop_requested()) { span.set_outcome(telemetry::Outcome::cancelled); throw MusicReplayCancelled(); }
  const auto initial_fingerprint = library_detail::fingerprint_file(path, cancel);
  if (initial_fingerprint.status != library_detail::FingerprintStatus::ok) {
    if (initial_fingerprint.status == library_detail::FingerprintStatus::cancelled) { span.set_outcome(telemetry::Outcome::cancelled); throw MusicReplayCancelled(); }
    span.set_error("music_replay.fingerprint_failed", initial_fingerprint.diagnostic);
    throw std::runtime_error("Replay source fingerprint failed: " + initial_fingerprint.diagnostic);
  }
  FileReader file(path, epoch);
  const auto meta = file.metadata();
  const double audio_duration_s = meta.sample_rate ? static_cast<double>(meta.frames) / static_cast<double>(meta.sample_rate) : 0.0;
  span.set_attribute("beatglass.audio.format", meta.format);
  span.set_attribute("beatglass.audio.sample_rate", static_cast<std::int64_t>(meta.sample_rate));
  span.set_attribute("beatglass.audio.duration_s", audio_duration_s);
  CausalMusicReplay replay;
  std::vector<float> samples(512 * static_cast<std::size_t>(meta.channels));
  CausalMusicState state; state.sample_rate = meta.sample_rate; state.tempo.epoch = epoch;
  while (true) {
    const auto read = file.read(samples, cancel);
    if (read.status == FileReadStatus::cancelled) { span.set_outcome(telemetry::Outcome::cancelled); throw MusicReplayCancelled(); }
    if (read.status == FileReadStatus::end) break;
    state = replay.process(read.block, observer, tonal_observer);
    if (state_observer) state_observer(state);
  }
  const auto final_fingerprint = library_detail::fingerprint_file(path, cancel);
  if (final_fingerprint.status != library_detail::FingerprintStatus::ok || final_fingerprint.digest != initial_fingerprint.digest || final_fingerprint.size != initial_fingerprint.size) {
    if (final_fingerprint.status == library_detail::FingerprintStatus::cancelled) { span.set_outcome(telemetry::Outcome::cancelled); throw MusicReplayCancelled(); }
    span.set_error("music_replay.source_changed", "Replay source changed during analysis");
    throw std::runtime_error("Replay source changed during analysis");
  }
  if (state.tempo.bpm) span.set_attribute("beatglass.tempo.bpm", static_cast<double>(*state.tempo.bpm));
  if (state.rolling_key) span.set_attribute("beatglass.tonal.key", *state.rolling_key);
  const double elapsed_s = span.elapsed_s();
  if (audio_duration_s > 0.0 && elapsed_s > 0.0) {
    const double rtf = elapsed_s / audio_duration_s;
    span.set_attribute("beatglass.audio.rtf", rtf);
    telemetry::record_metric(telemetry::MetricId::dsp_realtime_factor, rtf);
  }
  return state;
}
}
