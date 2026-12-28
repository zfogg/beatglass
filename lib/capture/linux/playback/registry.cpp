#include "beatglass/capture/linux_playback.hpp"
#include <cstdlib>
#include <string_view>

namespace beatglass::linux_audio {
namespace {
bool equals_ascii_ci(std::string_view a, std::string_view b) noexcept {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const unsigned char ca = static_cast<unsigned char>(a[i]);
    const unsigned char cb = static_cast<unsigned char>(b[i]);
    const char la = (ca >= 'A' && ca <= 'Z') ? static_cast<char>(ca - 'A' + 'a') : static_cast<char>(ca);
    const char lb = (cb >= 'A' && cb <= 'Z') ? static_cast<char>(cb - 'A' + 'a') : static_cast<char>(cb);
    if (la != lb) return false;
  }
  return true;
}

std::optional<PlaybackBackendKind> configured_backend_from_env() noexcept {
  if (const char* env = std::getenv("BEATGLASS_AUDIO_BACKEND"); env && *env) {
    if (const auto parsed = parse_backend_name(env);
        parsed && *parsed != PlaybackBackendKind::auto_select) {
      return parsed;
    }
  }
  return std::nullopt;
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
  if (equals_ascii_ci(text, "auto")) return PlaybackBackendKind::auto_select;
  if (equals_ascii_ci(text, "pipewire") || equals_ascii_ci(text, "pw")) {
    return PlaybackBackendKind::pipewire;
  }
  if (equals_ascii_ci(text, "pulseaudio") || equals_ascii_ci(text, "pulse") ||
      equals_ascii_ci(text, "pa")) {
    return PlaybackBackendKind::pulseaudio;
  }
  if (equals_ascii_ci(text, "alsa")) return PlaybackBackendKind::alsa;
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
    if (const auto configured = configured_backend_from_env()) {
      if (auto explicit_backend = create_exact(*configured)) return explicit_backend;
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
    if (const auto configured = configured_backend_from_env();
        configured && create_exact(*configured)) {
      order.push_back(*configured);
    } else {
      order = available_playback_backends();
    }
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
