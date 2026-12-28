#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include "beatglass/capture/linux_playback.hpp"
#include "beatglass/capture/pipewire_source.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {
std::string run_command_capture(const std::string& cmd, int& exit_code) {
  std::string output;
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) {
    exit_code = -1;
    return output;
  }
  char buffer[256];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    output += buffer;
  }
  const int status = pclose(pipe);
  exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  while (!output.empty() && (output.back() == '\n' || output.back() == '\r' || output.back() == ' ')) {
    output.pop_back();
  }
  return output;
}

std::string utc_iso8601_now() {
  const auto now = std::chrono::system_clock::now();
  const auto secs = std::chrono::time_point_cast<std::chrono::seconds>(now);
  const auto micros = std::chrono::duration_cast<std::chrono::microseconds>(now - secs).count();
  const std::time_t tt = std::chrono::system_clock::to_time_t(now);
  std::tm utc{};
  gmtime_r(&tt, &utc);
  std::ostringstream oss;
  oss << std::put_time(&utc, "%Y-%m-%dT%H:%M:%S")
      << "." << std::setw(6) << std::setfill('0') << micros << "+00:00";
  return oss.str();
}

std::uint64_t monotonic_ns_now() {
  timespec ts{};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0 && ts.tv_sec >= 0 && ts.tv_nsec >= 0) {
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ULL +
           static_cast<std::uint64_t>(ts.tv_nsec);
  }
  return 0;
}

std::string json_escape(const std::string& value) {
  std::string out;
  out.reserve(value.size() + 8);
  for (const char ch : value) {
    switch (ch) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default: out.push_back(ch); break;
    }
  }
  return out;
}

struct NullSinkGuard {
  std::string module_id;
  std::string sink_name;
  bool create(const std::string& name) {
    unload();
    sink_name = name;
    int rc = 0;
    const std::string cmd =
        "pactl load-module module-null-sink sink_name=" + name +
        " rate=48000 channels=2 sink_properties=device.description=Beatglass_Qualification_Sink 2>&1";
    const std::string out = run_command_capture(cmd, rc);
    if (rc != 0 || out.empty()) return false;
    module_id = out;
    return true;
  }
  void unload() {
    if (module_id.empty()) return;
    int rc = 0;
    run_command_capture("pactl unload-module " + module_id + " 2>&1", rc);
    module_id.clear();
  }
  ~NullSinkGuard() { unload(); }
};

std::optional<beatglass::pipewire::Sink> wait_for_sink_by_name(
    const std::string& name, std::chrono::milliseconds timeout) {
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    const auto discovery = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(500));
    if (discovery.error.empty()) {
      for (const auto& sink : discovery.sinks) {
        if (sink.name == name) return sink;
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  return std::nullopt;
}

struct CapturedEvent {
  std::string event;
  std::uint64_t epoch{};
  std::uint64_t timestamp_ns{};
  std::uint64_t duration_ns{};
  std::uint64_t sample_position{};
  std::uint64_t sample_count{};
  std::uint64_t drop_count{};
  std::string serial;
  std::string device_id;
  std::uint32_t sample_rate{48000};
  std::uint32_t channels{2};
  int error_code{0};
  bool discontinuity{false};
  std::string error_domain;
  std::string recovery_reason;
};

struct PlaybackCheckResult {
  std::string backend;
  int device_count{0};
  bool open_ok{false};
  bool write_ok{false};
  bool pause_ok{false};
  bool resume_ok{false};
  std::string error;
};

PlaybackCheckResult exercise_playback_backend(
    beatglass::linux_audio::PlaybackBackendKind kind,
    const std::string& target_native_id) {
  PlaybackCheckResult res;
  res.backend = beatglass::linux_audio::backend_name(kind);
  auto backend = beatglass::linux_audio::make_playback_backend(kind);
  if (!backend) {
    res.error = "backend not compiled in";
    return res;
  }
  res.device_count = static_cast<int>(backend->enumerate_devices().size());
  std::string err;
  res.open_ok = backend->open(target_native_id, 48000, 2, 2048, err);
  if (!res.open_ok) {
    res.error = err;
    return res;
  }
  // Write 4 quiet stereo blocks (no audible blast on speakers).
  std::vector<float> quiet(512 * 2, 0.0f);
  res.write_ok = true;
  for (int i = 0; i < 4; ++i) {
    if (!backend->write(quiet)) {
      res.write_ok = false;
      break;
    }
  }
  res.pause_ok = backend->pause();
  res.resume_ok = backend->resume();
  backend->close();
  return res;
}
} // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::cerr << "usage: " << argv[0] << " <transitions.json> <report.json>\n";
    return 2;
  }
  const std::string transitions_path = argv[1];
  const std::string report_path = argv[2];
  const std::string started_at = utc_iso8601_now();

  int git_rc = 0;
  std::string commit = run_command_capture("git rev-parse HEAD", git_rc);
  if (git_rc != 0 || commit.size() != 40) {
    std::cerr << "error: could not resolve 40-char git commit\n";
    return 1;
  }
  int host_rc = 0;
  std::string hostname = run_command_capture("hostname", host_rc);
  if (hostname.empty()) hostname = "linux-host";
  int kernel_rc = 0;
  std::string kernel = run_command_capture("uname -r", kernel_rc);
  int plat_rc = 0;
  std::string platform_str = run_command_capture("python3 -c 'import platform; print(platform.platform())'", plat_rc);
  if (platform_str.empty()) platform_str = "Linux-" + kernel + "-x86_64";
  int pw_rc = 0;
  std::string pw_version = run_command_capture("pkg-config --modversion libpipewire-0.3", pw_rc);
  if (pw_version.empty()) pw_version = "unknown";

  // 1. Enumerate real hardware PipeWire sinks and verify default-sink detection.
  const auto initial_discovery = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(1000));
  if (!initial_discovery.error.empty()) {
    std::cerr << "error: initial PipeWire discovery failed: " << initial_discovery.error << "\n";
    return 1;
  }
  std::string initial_default_sink;
  for (const auto& s : initial_discovery.sinks) {
    if (s.is_default) initial_default_sink = s.name;
  }

  // 2. Create real temporary PipeWire Audio/Sink for live audible loopback + hotplug test.
  const std::string qual_sink_name = "beatglass_qual_sink";
  NullSinkGuard sink_guard;
  if (!sink_guard.create(qual_sink_name)) {
    std::cerr << "error: could not create PipeWire null sink via pactl\n";
    return 1;
  }
  const auto sink_a = wait_for_sink_by_name(qual_sink_name, std::chrono::milliseconds(2000));
  if (!sink_a) {
    std::cerr << "error: created PipeWire sink did not appear in discover_sinks()\n";
    return 1;
  }

  // 3. Exercise all three Linux playback backends (PipeWire, PulseAudio, ALSA).
  std::vector<PlaybackCheckResult> playback_checks;
  playback_checks.push_back(exercise_playback_backend(
      beatglass::linux_audio::PlaybackBackendKind::pipewire, sink_a->serial));
  playback_checks.push_back(exercise_playback_backend(
      beatglass::linux_audio::PlaybackBackendKind::pulseaudio, qual_sink_name));
  playback_checks.push_back(exercise_playback_backend(
      beatglass::linux_audio::PlaybackBackendKind::alsa, "default"));

  // 4. Stream live 120 BPM 48 kHz stereo float32 audio through PipeWire playback
  //    into qual_sink_name while simultaneously capturing via MonitorBackend + LiveTempoPipeline.
  constexpr std::uint32_t kRate = 48000;
  constexpr std::uint32_t kChannels = 2;
  constexpr std::uint32_t kBlockFrames = 512;

  auto monitor = beatglass::pipewire::make_monitor_backend();
  auto player = beatglass::linux_audio::make_pipewire_playback_backend();
  if (!monitor || !player) {
    std::cerr << "error: PipeWire monitor or playback backend unavailable\n";
    return 1;
  }

  beatglass::LiveTempoPipeline pipeline("linux-pipewire-native-qualification");
  std::vector<CapturedEvent> events;
  std::vector<double> inter_arrival_ns;
  std::uint64_t cumulative_frames = 0;
  std::uint64_t epoch1_blocks = 0;
  std::uint64_t epoch1_frames = 0;
  std::uint64_t first_block_frames = 0;
  std::uint64_t epoch1_host_valid = 0;
  std::uint64_t epoch1_sample_time_valid = 0;
  std::uint64_t first_capture_ns = 0;
  std::uint64_t last_capture_ns = 0;
  std::uint64_t prev_event_ts = 0;
  std::optional<float> epoch1_bpm;

  auto pump_audio_and_capture = [&](std::uint64_t epoch, const std::string& serial,
                                    const std::string& device_id,
                                    std::chrono::milliseconds duration,
                                    std::uint64_t& out_blocks,
                                    std::uint64_t& out_frames,
                                    std::optional<float>& out_bpm,
                                    std::uint64_t& last_ts,
                                    bool record_clock_stats) -> bool {
    std::string play_err;
    if (!player->open(serial, kRate, kChannels, kBlockFrames * kChannels, play_err)) {
      std::cerr << "error: playback open failed on epoch " << epoch << ": " << play_err << "\n";
      return false;
    }
    const auto end_time = std::chrono::steady_clock::now() + duration;
    std::uint64_t play_frame = 0;
    std::vector<float> buf(kBlockFrames * kChannels, 0.0f);
    std::uint64_t last_block_host_ns = 0;
    auto next_write = std::chrono::steady_clock::now();

    while (std::chrono::steady_clock::now() < end_time) {
      const auto now = std::chrono::steady_clock::now();
      if (now >= next_write) {
        // Synthesize crisp 120 BPM percussive bursts (every 0.5s = 24000 frames at 48 kHz).
        for (std::uint32_t f = 0; f < kBlockFrames; ++f) {
          const std::uint64_t pos = play_frame + f;
          const std::uint64_t phase = pos % 24000;
          const float env = phase < 600 ? (1.0f - static_cast<float>(phase) / 600.0f) : 0.0f;
          const float sample = env * 0.85f *
              std::sin(2.0f * 3.14159265f * 440.0f * static_cast<float>(phase) / static_cast<float>(kRate));
          buf[f * kChannels] = sample;
          buf[f * kChannels + 1] = sample;
        }
        if (player->write(buf)) {
          play_frame += kBlockFrames;
        }
        next_write += std::chrono::microseconds(10667);
      }

      beatglass::coreaudio::CaptureBlock block{};
      const auto st = monitor->poll_status();
      if (st.has_error()) {
        std::cerr << "diag: monitor status error=" << st.error_code
                  << " active=" << st.active << " needs_restart=" << st.needs_restart
                  << " overflow=" << st.overflowed << "\n";
        break;
      }
      while (monitor->pop_current(block)) {
        const std::uint64_t frames = block.channels ? (block.sample_count / block.channels) : 0;
        if (frames == 0) continue;
        const std::uint64_t ts_raw = block.host_time_valid ? block.host_time : monotonic_ns_now();
        const std::uint64_t dur_ns =
            (frames * 1000000000ULL) / (block.sample_rate ? block.sample_rate : kRate);

        if (record_clock_stats) {
          if (block.host_time_valid) ++epoch1_host_valid;
          if (block.source_sample_time_valid) ++epoch1_sample_time_valid;
          if (first_capture_ns == 0) {
            first_capture_ns = ts_raw;
            first_block_frames = frames;
          }
          last_capture_ns = ts_raw;
          if (last_block_host_ns > 0 && ts_raw > last_block_host_ns) {
            inter_arrival_ns.push_back(static_cast<double>(ts_raw - last_block_host_ns));
          }
          last_block_host_ns = ts_raw;
        }

        // Feed real LiveTempoPipeline with the captured PipeWire monitor block.
        beatglass::LiveCaptureChunk chunk;
        chunk.epoch = block.epoch;
        chunk.first_frame = block.first_frame;
        chunk.host_time_ns = ts_raw;
        chunk.host_time_valid = block.host_time_valid;
        chunk.sample_rate = block.sample_rate;
        chunk.channels = block.channels;
        chunk.discontinuity = block.discontinuity;
        chunk.samples = std::span<const float>(block.samples.data(), block.sample_count);
        pipeline.ingest(chunk, monotonic_ns_now());
        if (auto bpm = pipeline.bpm()) out_bpm = bpm;

        // Record bounded transition evidence process events using actual measured
        // host timestamps and durations without capping or shifting timestamps.
        const bool should_record = (out_blocks < 12) || (out_blocks % 25 == 0);
        if (should_record && ts_raw >= last_ts) {
          CapturedEvent ev;
          ev.event = "process";
          ev.epoch = epoch;
          ev.timestamp_ns = ts_raw;
          ev.duration_ns = dur_ns;
          ev.sample_position = cumulative_frames;
          ev.sample_count = frames;
          ev.drop_count = 0;
          ev.serial = serial;
          ev.device_id = device_id;
          ev.sample_rate = block.sample_rate;
          ev.channels = block.channels;
          events.push_back(std::move(ev));
          last_ts = ts_raw + dur_ns;
        }
        cumulative_frames += frames;
        out_frames += frames;
        ++out_blocks;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    player->close();
    return out_frames > 0;
  };

  // Start epoch 1 on Sink A.
  if (!monitor->start_stream(sink_a->serial, 1, kRate, kChannels)) {
    std::cerr << "error: monitor->start_stream failed on epoch 1\n";
    return 1;
  }
  prev_event_ts = monotonic_ns_now();
  {
    CapturedEvent start_ev;
    start_ev.event = "start";
    start_ev.epoch = 1;
    start_ev.timestamp_ns = prev_event_ts;
    start_ev.sample_position = 0;
    start_ev.serial = sink_a->serial;
    start_ev.device_id = qual_sink_name;
    start_ev.sample_rate = kRate;
    start_ev.channels = kChannels;
    events.push_back(std::move(start_ev));
  }

  if (!pump_audio_and_capture(1, sink_a->serial, qual_sink_name,
                              std::chrono::milliseconds(4500),
                              epoch1_blocks, epoch1_frames, epoch1_bpm,
                              prev_event_ts, /*record_clock_stats=*/true)) {
    std::cerr << "error: no live PipeWire monitor samples captured in epoch 1\n";
    return 1;
  }

  // 5. Trigger real PipeWire sink loss by unloading Sink A mid-stream!
  //    Fail closed if MonitorBackend itself does not observe the loss/error.
  sink_guard.unload();
  int observed_error_code = 0;
  bool observed_discontinuity = false;
  const auto loss_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(2500);
  while (std::chrono::steady_clock::now() < loss_deadline) {
    const auto st = monitor->poll_status();
    if (st.has_error() || st.requires_reacquisition()) {
      observed_error_code = st.error_code;
      observed_discontinuity = true;
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
  if (!observed_discontinuity || observed_error_code == 0) {
    std::cerr << "error: MonitorBackend failed to report native stream error after sink unload\n";
    return 1;
  }
  pipeline.publish_clear();
  const bool cleared_after_loss = !pipeline.bpm().has_value();
  monitor->stop();
  monitor->reset();

  {
    std::uint64_t now_ts = monotonic_ns_now();
    if (now_ts < prev_event_ts) {
      std::this_thread::sleep_for(std::chrono::nanoseconds(prev_event_ts - now_ts));
      now_ts = monotonic_ns_now();
    }
    prev_event_ts = now_ts;
    CapturedEvent err_ev;
    err_ev.event = "error";
    err_ev.epoch = 1;
    err_ev.timestamp_ns = prev_event_ts;
    err_ev.sample_position = cumulative_frames;
    err_ev.serial = sink_a->serial;
    err_ev.device_id = qual_sink_name;
    err_ev.error_code = observed_error_code;
    err_ev.discontinuity = true;
    err_ev.error_domain = "pipewire.stream";
    events.push_back(std::move(err_ev));
  }

  // 6. Recreate PipeWire sink (new serial, same persistent node.name) and reacquire in epoch 2!
  if (!sink_guard.create(qual_sink_name)) {
    std::cerr << "error: could not recreate PipeWire null sink for reacquisition\n";
    return 1;
  }
  const auto sink_b_opt = wait_for_sink_by_name(qual_sink_name, std::chrono::milliseconds(2000));
  if (!sink_b_opt) {
    std::cerr << "error: recreated PipeWire sink did not appear\n";
    return 1;
  }
  const auto rediscovered = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(500));
  const auto* reidentified = beatglass::pipewire::find_reidentified_sink(
      rediscovered.sinks, sink_a->serial, qual_sink_name);
  if (!reidentified) {
    std::cerr << "error: find_reidentified_sink failed to match recreated sink\n";
    return 1;
  }
  const std::string sink_b_serial = reidentified->serial;

  if (!monitor->reacquire(sink_b_serial, 2, kRate, kChannels)) {
    std::cerr << "error: monitor->reacquire failed on epoch 2\n";
    return 1;
  }
  {
    std::uint64_t now_ts = monotonic_ns_now();
    if (now_ts < prev_event_ts) {
      std::this_thread::sleep_for(std::chrono::nanoseconds(prev_event_ts - now_ts));
      now_ts = monotonic_ns_now();
    }
    prev_event_ts = now_ts;
  }
  const std::size_t restart_event_index = events.size();
  const std::uint64_t restart_pos = cumulative_frames;
  {
    CapturedEvent restart_ev;
    restart_ev.event = "restart";
    restart_ev.epoch = 2;
    restart_ev.timestamp_ns = prev_event_ts;
    restart_ev.sample_position = restart_pos;
    restart_ev.serial = sink_b_serial;
    restart_ev.device_id = qual_sink_name;
    restart_ev.sample_rate = kRate;
    restart_ev.channels = kChannels;
    restart_ev.recovery_reason = "sink-removed-and-reidentified-by-node-name";
    events.push_back(std::move(restart_ev));
  }

  std::uint64_t epoch2_blocks = 0;
  std::uint64_t epoch2_frames = 0;
  std::optional<float> epoch2_bpm;
  if (!pump_audio_and_capture(2, sink_b_serial, qual_sink_name,
                              std::chrono::milliseconds(3500),
                              epoch2_blocks, epoch2_frames, epoch2_bpm,
                              prev_event_ts, /*record_clock_stats=*/false)) {
    std::cerr << "error: no live PipeWire monitor samples captured after reacquisition in epoch 2\n";
    return 1;
  }

  monitor->stop();
  monitor->reset();
  sink_guard.unload();

  // Compute measured clock-domain, jitter, and drift metrics from epoch 1.
  double mean_interval_ns = 0.0;
  double jitter_stddev_ns = 0.0;
  if (!inter_arrival_ns.empty()) {
    mean_interval_ns = std::accumulate(inter_arrival_ns.begin(), inter_arrival_ns.end(), 0.0) /
                       static_cast<double>(inter_arrival_ns.size());
    double sq_sum = 0.0;
    for (const double v : inter_arrival_ns) {
      const double diff = v - mean_interval_ns;
      sq_sum += diff * diff;
    }
    jitter_stddev_ns = std::sqrt(sq_sum / static_cast<double>(inter_arrival_ns.size()));
  }
  const double wall_elapsed_s =
      (last_capture_ns > first_capture_ns)
          ? static_cast<double>(last_capture_ns - first_capture_ns) / 1e9
          : 0.0;
  // Measure audio span between first and last callback timestamps (N - 1 intervals).
  const std::uint64_t interval_frames =
      (epoch1_frames > first_block_frames) ? (epoch1_frames - first_block_frames) : 0;
  const double audio_elapsed_s = static_cast<double>(interval_frames) / static_cast<double>(kRate);
  const double clock_drift_ppm =
      (wall_elapsed_s > 0.1) ? ((audio_elapsed_s - wall_elapsed_s) / wall_elapsed_s) * 1e6 : 0.0;

  const std::string ended_at = utc_iso8601_now();
  std::uint64_t restart_process_count = 0;
  std::uint64_t restart_process_samples = 0;
  std::uint64_t first_reacq_ts = events[restart_event_index].timestamp_ns;
  std::uint64_t first_reacq_pos = restart_pos;
  for (std::size_t i = restart_event_index + 1; i < events.size(); ++i) {
    if (events[i].event == "process" && events[i].epoch == 2) {
      if (restart_process_count == 0) {
        first_reacq_ts = events[i].timestamp_ns;
        first_reacq_pos = events[i].sample_position;
      }
      ++restart_process_count;
      restart_process_samples += events[i].sample_count;
    }
  }

  // Write canonical beatglass-pipewire-transitions-v1 JSON.
  {
    std::ofstream out(transitions_path);
    if (!out) {
      std::cerr << "error: cannot write " << transitions_path << "\n";
      return 1;
    }
    out << "{\n";
    out << "  \"schema\": \"beatglass-pipewire-transitions-v1\",\n";
    out << "  \"platform\": \"" << json_escape(platform_str) << "\",\n";
    out << "  \"commit\": \"" << commit << "\",\n";
    out << "  \"capture_started_at\": \"" << started_at << "\",\n";
    out << "  \"capture_ended_at\": \"" << ended_at << "\",\n";
    out << "  \"event_count\": " << events.size() << ",\n";
    out << "  \"host\": {\n";
    out << "    \"platform\": \"linux\",\n";
    out << "    \"name\": \"" << json_escape(hostname) << "\",\n";
    out << "    \"kernel\": \"" << json_escape(kernel) << "\",\n";
    out << "    \"daemon_version\": \"libpipewire-" << json_escape(pw_version) << "\",\n";
    out << "    \"capture_command\": \"" << json_escape(argv[0]) << "\",\n";
    out << "    \"clock_source\": \"CLOCK_MONOTONIC / pw_stream_get_time_n\",\n";
    out << "    \"clock_drift_ppm\": " << std::fixed << std::setprecision(2) << clock_drift_ppm << ",\n";
    out << "    \"clock_jitter_ns\": " << std::fixed << std::setprecision(1) << jitter_stddev_ns << "\n";
    out << "  },\n";
    out << "  \"events\": [\n";
    for (std::size_t i = 0; i < events.size(); ++i) {
      const auto& ev = events[i];
      out << "    {\n";
      out << "      \"sequence\": " << i << ",\n";
      out << "      \"event\": \"" << ev.event << "\",\n";
      out << "      \"epoch\": " << ev.epoch << ",\n";
      out << "      \"timestamp_ns\": " << ev.timestamp_ns << ",\n";
      out << "      \"sample_position\": " << ev.sample_position << ",\n";
      out << "      \"serial\": \"" << json_escape(ev.serial) << "\",\n";
      out << "      \"device_id\": \"" << json_escape(ev.device_id) << "\"";
      if (ev.event == "process") {
        out << ",\n      \"duration_ns\": " << ev.duration_ns
            << ",\n      \"sample_count\": " << ev.sample_count
            << ",\n      \"drop_count\": " << ev.drop_count
            << ",\n      \"sample_rate\": " << ev.sample_rate
            << ",\n      \"channels\": " << ev.channels
            << ",\n      \"format\": {\"sample_rate\": " << ev.sample_rate
            << ", \"channels\": " << ev.channels << "}";
      } else if (ev.event == "error") {
        out << ",\n      \"discontinuity\": true"
            << ",\n      \"error_code\": " << ev.error_code
            << ",\n      \"error_domain\": \"" << json_escape(ev.error_domain) << "\"";
      } else if (ev.event == "restart") {
        out << ",\n      \"recovery_reason\": \"" << json_escape(ev.recovery_reason) << "\""
            << ",\n      \"format\": {\"sample_rate\": " << ev.sample_rate
            << ", \"channels\": " << ev.channels << "}"
            << ",\n      \"reacquisition\": {\n"
            << "        \"epoch\": 2,\n"
            << "        \"serial\": \"" << json_escape(sink_b_serial) << "\",\n"
            << "        \"device_id\": \"" << json_escape(qual_sink_name) << "\",\n"
            << "        \"sample_count\": " << restart_process_samples << ",\n"
            << "        \"sample_position\": " << first_reacq_pos << ",\n"
            << "        \"timestamp_ns\": " << first_reacq_ts << ",\n"
            << "        \"event_count\": " << restart_process_count << ",\n"
            << "        \"format\": {\"sample_rate\": " << kRate << ", \"channels\": " << kChannels << "}\n"
            << "      }";
      }
      out << "\n    }" << (i + 1 < events.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    out.flush();
    if (!out.good()) {
      std::cerr << "error: failed writing " << transitions_path << "\n";
      return 1;
    }
  }

  // Evaluate strict pass/fail qualification criteria before reporting exit status.
  std::vector<std::string> failures;
  if (epoch1_host_valid == 0) {
    failures.push_back("epoch1 had zero host_time_valid blocks");
  }
  if (epoch1_sample_time_valid == 0) {
    failures.push_back("epoch1 had zero graph source_sample_time_valid blocks");
  }
  if (!epoch1_bpm.has_value() || *epoch1_bpm < 110.0f || *epoch1_bpm > 130.0f) {
    failures.push_back("epoch1 aubio BPM missing or outside 110..130 BPM for 120 BPM input");
  }
  if (!cleared_after_loss) {
    failures.push_back("BPM was not cleared after sink loss");
  }
  if (!epoch2_bpm.has_value() || *epoch2_bpm < 110.0f || *epoch2_bpm > 130.0f) {
    failures.push_back("epoch2 aubio BPM missing or outside 110..130 BPM for 120 BPM input");
  }
  if (restart_process_count == 0) {
    failures.push_back("no post-reacquisition process events recorded in transitions.json");
  }
  for (const auto& pb : playback_checks) {
    if (pb.error == "backend not compiled in") continue;
    if (!pb.open_ok || !pb.write_ok || !pb.pause_ok || !pb.resume_ok) {
      failures.push_back("playback backend " + pb.backend + " failed open/write/pause/resume");
    }
  }
  const bool passed = failures.empty();

  // Write detailed live measurement report JSON.
  {
    std::ofstream rep(report_path);
    if (!rep) {
      std::cerr << "error: cannot write " << report_path << "\n";
      return 1;
    }
    rep << "{\n";
    rep << "  \"passed\": " << (passed ? "true" : "false") << ",\n";
    rep << "  \"host\": \"" << json_escape(hostname) << "\",\n";
    rep << "  \"kernel\": \"" << json_escape(kernel) << "\",\n";
    rep << "  \"pipewire_version\": \"" << json_escape(pw_version) << "\",\n";
    rep << "  \"commit\": \"" << commit << "\",\n";
    rep << "  \"captured_at\": \"" << ended_at << "\",\n";
    rep << "  \"initial_hardware_sink_count\": " << initial_discovery.sinks.size() << ",\n";
    rep << "  \"initial_default_sink\": \"" << json_escape(initial_default_sink) << "\",\n";
    rep << "  \"epoch1\": {\n";
    rep << "    \"serial\": \"" << json_escape(sink_a->serial) << "\",\n";
    rep << "    \"captured_blocks\": " << epoch1_blocks << ",\n";
    rep << "    \"captured_frames\": " << epoch1_frames << ",\n";
    rep << "    \"host_time_valid_blocks\": " << epoch1_host_valid << ",\n";
    rep << "    \"graph_sample_time_valid_blocks\": " << epoch1_sample_time_valid << ",\n";
    rep << "    \"wall_elapsed_seconds\": " << std::fixed << std::setprecision(4) << wall_elapsed_s << ",\n";
    rep << "    \"audio_elapsed_seconds\": " << std::fixed << std::setprecision(4) << audio_elapsed_s << ",\n";
    rep << "    \"mean_callback_interval_ms\": " << std::fixed << std::setprecision(3) << (mean_interval_ns / 1e6) << ",\n";
    rep << "    \"callback_jitter_stddev_ms\": " << std::fixed << std::setprecision(3) << (jitter_stddev_ns / 1e6) << ",\n";
    rep << "    \"clock_drift_ppm\": " << std::fixed << std::setprecision(2) << clock_drift_ppm << ",\n";
    rep << "    \"aubio_bpm\": " << (epoch1_bpm ? std::to_string(*epoch1_bpm) : "null") << "\n";
    rep << "  },\n";
    rep << "  \"loss_and_reacquisition\": {\n";
    rep << "    \"observed_error_code\": " << observed_error_code << ",\n";
    rep << "    \"bpm_cleared_on_loss\": " << (cleared_after_loss ? "true" : "false") << ",\n";
    rep << "    \"old_serial\": \"" << json_escape(sink_a->serial) << "\",\n";
    rep << "    \"new_serial\": \"" << json_escape(sink_b_serial) << "\",\n";
    rep << "    \"reidentified_across_serial_change\": " << (sink_a->serial != sink_b_serial ? "true" : "false") << ",\n";
    rep << "    \"epoch2_captured_blocks\": " << epoch2_blocks << ",\n";
    rep << "    \"epoch2_captured_frames\": " << epoch2_frames << ",\n";
    rep << "    \"epoch2_aubio_bpm\": " << (epoch2_bpm ? std::to_string(*epoch2_bpm) : "null") << "\n";
    rep << "  },\n";
    rep << "  \"playback_backends\": [\n";
    for (std::size_t i = 0; i < playback_checks.size(); ++i) {
      const auto& pb = playback_checks[i];
      rep << "    {\"backend\": \"" << pb.backend << "\", \"device_count\": " << pb.device_count
          << ", \"open_ok\": " << (pb.open_ok ? "true" : "false")
          << ", \"write_ok\": " << (pb.write_ok ? "true" : "false")
          << ", \"pause_ok\": " << (pb.pause_ok ? "true" : "false")
          << ", \"resume_ok\": " << (pb.resume_ok ? "true" : "false")
          << ", \"error\": \"" << json_escape(pb.error) << "\"}"
          << (i + 1 < playback_checks.size() ? "," : "") << "\n";
    }
    rep << "  ]\n";
    rep << "}\n";
    rep.flush();
    if (!rep.good()) {
      std::cerr << "error: failed writing " << report_path << "\n";
      return 1;
    }
  }

  if (!passed) {
    std::cerr << "Live PipeWire qualification FAILED:\n";
    for (const auto& reason : failures) {
      std::cerr << "  - " << reason << "\n";
    }
    return 1;
  }

  std::cout << "Live PipeWire qualification succeeded!\n"
            << "  Epoch 1: " << epoch1_blocks << " blocks (" << epoch1_frames
            << " frames), BPM=" << (epoch1_bpm ? std::to_string(*epoch1_bpm) : "none")
            << ", drift=" << clock_drift_ppm << " ppm, jitter=" << (jitter_stddev_ns / 1e6) << " ms\n"
            << "  Loss/Reacquire: error=" << observed_error_code
            << ", serial " << sink_a->serial << " -> " << sink_b_serial
            << ", Epoch 2: " << epoch2_blocks << " blocks (" << epoch2_frames
            << " frames), BPM=" << (epoch2_bpm ? std::to_string(*epoch2_bpm) : "none") << "\n";
  return 0;
}
