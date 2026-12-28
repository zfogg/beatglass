#include "beatglass/core/file_analysis.hpp"
#include "beatglass/core/telemetry.hpp"
#include "state_label.hpp"
#include "beatglass/capture/source_selection.hpp"
#include <exception>
#include <iomanip>
#include <iostream>
#include <locale>
#include <string_view>

namespace {
constexpr std::string_view default_low = "#38bdf8";
constexpr std::string_view default_mid = "#a78bfa";
constexpr std::string_view default_high = "#f472b6";
void usage() { std::cout << "Usage: beatglass-cli [--help] [--version] [--source-mode <microphone|room-audio|system-output>] [--show-colors|--preview-colors|--reset-colors] [--replay] [--json] [--low-color <#rrggbb>] [--mid-color <#rrggbb>] [--high-color <#rrggbb>] [--] <audio-file>\n"; }
bool color_value(std::string_view value) {
  if (value.size() != 7 || value.front() != '#') return false;
  for (std::size_t i = 1; i < value.size(); ++i) {
    const char c = value[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
  }
  return true;
}
void json_string(std::string_view s) {
  constexpr char hex[] = "0123456789abcdef";
  std::cout << '"';
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') std::cout << '\\' << static_cast<char>(c);
    else if (c < 0x20) std::cout << "\\u00" << hex[c >> 4] << hex[c & 15];
    else std::cout << static_cast<char>(c);
  }
  std::cout << '"';
}
void print_colors(std::string_view low, std::string_view mid, std::string_view high, bool json) {
  if (json) {
    std::cout << "{\"type\":\"visualization_colors\",\"schema_version\":1,\"low\":";
    json_string(low); std::cout << ",\"mid\":"; json_string(mid); std::cout << ",\"high\":"; json_string(high); std::cout << "}\n";
    return;
  }
  std::cout << "visualization colors: low " << low << ", mid " << mid << ", high " << high << "\n";
}
void json_result(const char* type, const beatglass::TempoResult& r, std::string_view low, std::string_view mid, std::string_view high, std::string_view source_mode, std::uint64_t frame = 0, const beatglass::TrackAnalysisResult* music = nullptr) {
  std::cout << "{\"type\":\"" << type << "\",\"schema_version\":1";
  if (std::string_view(type) == "replay") std::cout << ",\"observed_through\":" << frame;
  std::cout << ",\"format\":"; json_string(r.metadata.format);
  std::cout << ",\"sample_rate\":" << r.metadata.sample_rate << ",\"channels\":" << r.metadata.channels
            << ",\"frames\":" << r.metadata.frames << ",\"duration_seconds\":"
            << (r.metadata.sample_rate ? static_cast<double>(r.metadata.frames) / r.metadata.sample_rate : 0.0)
            << ",\"beats\":" << (music && !music->beat_frames.empty() ? music->beat_frames.size() : r.beats)
            << ",\"bpm\":";
  const auto eff_bpm = (music && music->bpm) ? music->bpm : r.bpm;
  if (eff_bpm) std::cout << *eff_bpm; else std::cout << "null";
  if (music) {
    std::cout << ",\"key\":";
    if (music->track_key.key) json_string(music->track_key.key->label); else std::cout << "null";
    std::cout << ",\"camelot\":";
    if (music->track_key.key) json_string(music->track_key.key->camelot); else std::cout << "null";
    std::cout << ",\"alternative_key\":";
    if (music->track_key.alternative) json_string(music->track_key.alternative->label); else std::cout << "null";
    std::cout << ",\"harmony_uncertainty\":"; json_string(beatglass::uncertainty_label(music->track_key.uncertainty));
    std::cout << ",\"tempo_uncertainty\":"; json_string(beatglass::uncertainty_label(music->tempo_uncertainty));
    std::cout << ",\"chords\":[";
    const double sr = music->sample_rate > 0 ? static_cast<double>(music->sample_rate) : 44100.0;
    for (std::size_t i = 0; i < music->chords.size(); ++i) {
      if (i > 0) std::cout << ',';
      const auto& c = music->chords[i];
      std::cout << "{\"label\":"; json_string(c.chord.label);
      std::cout << ",\"start_frame\":" << c.start.frame << ",\"end_frame\":" << c.end.frame
                << ",\"start_seconds\":" << (static_cast<double>(c.start.frame) / sr)
                << ",\"end_seconds\":" << (static_cast<double>(c.end.frame) / sr) << '}';
    }
    std::cout << ']';
  }
  std::cout << ",\"state\":\"" << beatglass::cli::state_label(r.state) << "\",\"capture_source\":\"" << source_mode << "\",\"visualization_colors\":{";
  std::cout << "\"low\":"; json_string(low); std::cout << ",\"mid\":"; json_string(mid); std::cout << ",\"high\":"; json_string(high); std::cout << "}}\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
  std::cout.imbue(std::locale::classic());
  std::cout << std::setprecision(9);
  bool replay = false, json = false, positional_only = false, show_colors = false, reset_colors = false;
  std::string low_color(default_low), mid_color(default_mid), high_color(default_high), source_mode("system-output");
  std::filesystem::path path;
  for (int i = 1; i < argc; ++i) {
    const std::filesystem::path arg(argv[i]);
    if (!positional_only && arg == std::filesystem::path("--")) positional_only = true;
    else if (!positional_only && (arg == std::filesystem::path("--help") || arg == std::filesystem::path("-h"))) { usage(); return 0; }
    else if (!positional_only && (arg == std::filesystem::path("--version") || arg == std::filesystem::path("-V"))) { std::cout << "beatglass-cli " << BEATGLASS_VERSION << "\n"; return 0; }
    else if (!positional_only && (arg == std::filesystem::path("--show-colors") || arg == std::filesystem::path("--preview-colors")) && !show_colors) show_colors = true;
    else if (!positional_only && arg == std::filesystem::path("--reset-colors") && !reset_colors) { reset_colors = true; low_color = std::string(default_low); mid_color = std::string(default_mid); high_color = std::string(default_high); }
    else if (!positional_only && arg == std::filesystem::path("--replay") && !replay) replay = true;
    else if (!positional_only && arg == std::filesystem::path("--json") && !json) json = true;
    else if (!positional_only && arg == std::filesystem::path("--source-mode")) {
      if (i + 1 >= argc) { std::cerr << "error: --source-mode requires microphone, room-audio, or system-output\n"; return 2; }
      source_mode = std::filesystem::path(argv[++i]).string(); beatglass::CaptureSourceMode parsed{};
      if (!beatglass::capture_source_mode_name(source_mode, parsed)) { std::cerr << "error: invalid --source-mode " << source_mode << "; expected microphone, room-audio, or system-output\n"; return 2; }
    }
    else if (!positional_only && (arg == std::filesystem::path("--low-color") || arg == std::filesystem::path("--mid-color") || arg == std::filesystem::path("--high-color"))) {
      if (i + 1 >= argc) { usage(); return 2; }
      const std::string value = std::filesystem::path(argv[++i]).string();
      if (!color_value(value)) { std::cerr << "error: invalid " << arg.string() << " value " << value << "; expected #rrggbb\n"; return 2; }
      if (arg == std::filesystem::path("--low-color")) low_color = value;
      else if (arg == std::filesystem::path("--mid-color")) mid_color = value;
      else high_color = value;
    }
    else if (path.empty() && arg.native().size() && (positional_only || arg.native()[0] != '-')) path = arg;
    else { usage(); return 2; }
  }
  if (show_colors || reset_colors) {
    if (!path.empty() || replay) { std::cerr << "error: color preview/reset cannot be combined with an audio file or --replay\n"; return 2; }
    print_colors(low_color, mid_color, high_color, json);
    return 0;
  }
  if (path.empty()) { usage(); return 2; }
  beatglass::telemetry::TelemetryConfig otel_config;
  otel_config.service_name = "beatglass";
  otel_config.service_version = BEATGLASS_VERSION;
  otel_config.command_name = "beatglass-cli";
#ifndef _WIN32
  otel_config.argc = argc;
  otel_config.argv = argv;
#endif
  beatglass::telemetry::TelemetrySession otel_session(otel_config);
  beatglass::telemetry::SpanScope cli_span(beatglass::telemetry::OperationId::cli_run);
  cli_span.set_attribute("beatglass.cli.replay", replay);
  cli_span.set_attribute("beatglass.cli.json", json);
  cli_span.set_attribute("beatglass.capture.source_mode", source_mode);
  try {
    if (!replay) {
      const auto music = beatglass::analyze_music_file(path);
      beatglass::TempoResult r;
      r.metadata = {music.sample_rate, music.channels, music.total_frames, music.format};
      r.bpm = music.bpm;
      r.beats = static_cast<unsigned>(std::min<std::size_t>(music.beat_frames.size(), std::numeric_limits<unsigned>::max()));
      r.state = (music.bpm || music.track_key.key || !music.chords.empty())
          ? beatglass::TrackingState::tracking : beatglass::TrackingState::silent;
      cli_span.set_attribute("beatglass.audio.format", r.metadata.format);
      cli_span.set_attribute("beatglass.tempo.beats", static_cast<std::int64_t>(r.beats));
      if (r.bpm) cli_span.set_attribute("beatglass.tempo.bpm", static_cast<double>(*r.bpm));
      cli_span.set_attribute("beatglass.tracking.state", beatglass::cli::state_label(r.state));
      if (json) { json_result("result", r, low_color, mid_color, high_color, source_mode, 0, &music); return 0; }
      std::cout << "format: " << r.metadata.format << "\nsample rate: " << r.metadata.sample_rate
                << "\nchannels: " << r.metadata.channels << "\nframes: " << r.metadata.frames
                << "\nduration seconds: " << music.duration_seconds << "\nbeats: " << r.beats << "\ntempo: ";
      if (r.bpm) std::cout << *r.bpm << " BPM (" << beatglass::uncertainty_label(music.tempo_uncertainty) << ")\n";
      else std::cout << "unknown\n";
      std::cout << "key: ";
      if (music.track_key.key) {
        std::cout << music.track_key.key->label << " (" << music.track_key.key->camelot << ", "
                  << beatglass::uncertainty_label(music.track_key.uncertainty) << ")";
        if (music.track_key.alternative) {
          std::cout << " · alt: " << music.track_key.alternative->label
                    << " (" << music.track_key.alternative->camelot << ")";
        }
        std::cout << "\n";
      } else {
        std::cout << "unknown\n";
      }
      std::cout << "chords: " << music.chords.size() << " segments\n";
      print_colors(low_color, mid_color, high_color, false); std::cout << "capture source: " << source_mode << "\n";
      return 0;
    }
    const auto r = beatglass::replay_file(path, [json, &low_color, &mid_color, &high_color, &source_mode](std::uint64_t frame, const beatglass::TempoResult& state) {
      if (json) { json_result("replay", state, low_color, mid_color, high_color, source_mode, frame); return; }
      const auto duration = state.metadata.sample_rate
          ? static_cast<double>(state.metadata.frames) / state.metadata.sample_rate : 0.0;
      std::cout << "observed frame: " << frame << " duration seconds: " << duration << " tempo: ";
      if (state.bpm) std::cout << *state.bpm; else std::cout << "unknown";
      std::cout << " state: " << beatglass::cli::state_label(state.state) << "\n";
    }, [json](const beatglass::ReplayBeat& beat) {
      if (!json) return;
      std::cout << "{\"type\":\"beat\",\"schema_version\":1,\"epoch\":" << beat.epoch
                << ",\"frame\":" << beat.frame << ",\"observed_through\":" << beat.observed_through << "}\n";
    });
    cli_span.set_attribute("beatglass.audio.format", r.metadata.format);
    cli_span.set_attribute("beatglass.tempo.beats", static_cast<std::int64_t>(r.beats));
    if (r.bpm) cli_span.set_attribute("beatglass.tempo.bpm", static_cast<double>(*r.bpm));
    cli_span.set_attribute("beatglass.tracking.state", beatglass::cli::state_label(r.state));
    if (json) { json_result("result", r, low_color, mid_color, high_color, source_mode); return 0; }
    std::cout << "format: " << r.metadata.format << "\nsample rate: " << r.metadata.sample_rate << "\nchannels: " << r.metadata.channels << "\nframes: " << r.metadata.frames << "\nduration seconds: " << (r.metadata.sample_rate ? static_cast<double>(r.metadata.frames) / r.metadata.sample_rate : 0.0) << "\nbeats: " << r.beats << "\ntempo: ";
    if (r.bpm) std::cout << *r.bpm << " BPM\n"; else std::cout << "unknown\n";
    print_colors(low_color, mid_color, high_color, false); std::cout << "capture source: " << source_mode << "\n";
  } catch (const std::exception& e) {
    cli_span.set_error("cli.run.failed", e.what());
    beatglass::telemetry::log(beatglass::telemetry::LogSeverity::error, std::string("beatglass-cli failed: ") + e.what(), __FILE__, __LINE__, __func__);
    std::cerr << "error: " << e.what() << "\n"; return 1;
  }
  return 0;
}
