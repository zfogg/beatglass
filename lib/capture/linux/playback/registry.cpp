#include "beatglass/capture/linux_playback.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>

namespace beatglass::linux_audio {
namespace {
std::string to_lower_ascii(std::string_view text) {
  std::string lowered;
  lowered.reserve(text.size());
  for (const unsigned char ch : text) {
    lowered.push_back(static_cast<char>(std::tolower(ch)));
  }
  return lowered;
}

std::unique_ptr<PlaybackBackend> create_exact(PlaybackBackendKind kind) {
  switch (kind) {
    case PlaybackBackendKind::pipewire: return make_pipewire_playback_backend();
    case PlaybackBackendKind::pulseaudio: return make_pulseaudio_playback_backend();
    case PlaybackBackendKind::alsa: return make_alsa_playback_backend();
    case PlaybackBackendKind::auto_select: return nullptr;
  }
  return nullptr;
}
} // namespace

const char* backend_name(PlaybackBackendKind kind) noexcept {
  switch (kind) {
    case PlaybackBackendKind::pipewire: return "PipeWire";
    case PlaybackBackendKind::pulseaudio: return "PulseAudio";
    case PlaybackBackendKind::alsa: return "ALSA";
    case PlaybackBackendKind::auto_select: return "Auto";
  }
  return "Unknown";
}

std::optional<PlaybackBackendKind> parse_backend_name(std::string_view text) noexcept {
  const auto lowered = to_lower_ascii(text);
  if (lowered == "auto") return PlaybackBackendKind::auto_select;
  if (lowered == "pipewire" || lowered == "pw") return PlaybackBackendKind::pipewire;
  if (lowered == "pulseaudio" || lowered == "pulse" || lowered == "pa") {
    return PlaybackBackendKind::pulseaudio;
  }
  if (lowered == "alsa") return PlaybackBackendKind::alsa;
  return std::nullopt;
}

std::vector<PlaybackBackendKind> available_playback_backends() {
  std::vector<PlaybackBackendKind> result;
#if defined(BEATGLASS_HAS_PIPEWIRE)
  result.push_back(PlaybackBackendKind::pipewire);
#endif
#if defined(BEATGLASS_HAS_PULSEAUDIO)
  result.push_back(PlaybackBackendKind::pulseaudio);
#endif
#if defined(BEATGLASS_HAS_ALSA)
  result.push_back(PlaybackBackendKind::alsa);
#endif
  return result;
}

std::unique_ptr<PlaybackBackend> make_playback_backend(PlaybackBackendKind preferred) {
  if (preferred == PlaybackBackendKind::auto_select) {
    if (const char* env = std::getenv("BEATGLASS_AUDIO_BACKEND"); env && *env) {
      if (const auto parsed = parse_backend_name(env);
          parsed && *parsed != PlaybackBackendKind::auto_select) {
        if (auto explicit_backend = create_exact(*parsed)) return explicit_backend;
      }
    }
    for (const auto kind : {PlaybackBackendKind::pipewire,
                            PlaybackBackendKind::pulseaudio,
                            PlaybackBackendKind::alsa}) {
      if (auto backend = create_exact(kind)) return backend;
    }
    return nullptr;
  }
  return create_exact(preferred);
}

std::vector<PlaybackDevice> enumerate_linux_playback_devices(PlaybackBackendKind preferred) {
  std::vector<PlaybackDevice> combined;
  std::vector<PlaybackBackendKind> order;
  if (preferred == PlaybackBackendKind::auto_select) {
    order = available_playback_backends();
  } else {
    order.push_back(preferred);
  }
  int next_id = 0;
  for (const auto kind : order) {
    auto backend = create_exact(kind);
    if (!backend) continue;
    for (auto device : backend->enumerate_devices()) {
      device.id = next_id++;
      device.backend = kind;
      combined.push_back(std::move(device));
    }
  }
  return combined;
}
} // namespace beatglass::linux_audio
