#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace beatglass::linux_audio {
/** Available Linux native audio playback backends. */
enum class PlaybackBackendKind { auto_select, pipewire, pulseaudio, alsa };

/** Return a stable human-readable name for a Linux playback backend. */
const char* backend_name(PlaybackBackendKind kind) noexcept;

/** Parse a backend selector string ("auto", "pipewire", "pulseaudio", "alsa"). */
std::optional<PlaybackBackendKind> parse_backend_name(std::string_view text) noexcept;

/** One enumerated Linux output device owned by a specific audio backend. */
struct PlaybackDevice {
  int id{};
  PlaybackBackendKind backend{PlaybackBackendKind::auto_select};
  std::string native_id;
  std::string name;
  bool is_default{false};
};

/** Control-thread interface for a Linux native PCM playback backend.
 * Implementations isolate native audio headers (PipeWire, PulseAudio, ALSA)
 * and keep any real-time callback allocation-free and lock-free. */
class PlaybackBackend {
public:
  virtual ~PlaybackBackend() = default;
  /** Identify which native audio stack backs this instance. */
  virtual PlaybackBackendKind kind() const noexcept = 0;
  /** Enumerate output devices visible to this backend on the calling control thread. */
  virtual std::vector<PlaybackDevice> enumerate_devices() const = 0;
  /** Open interleaved float32 output on ``native_id`` (empty selects backend default). */
  virtual bool open(const std::string& native_id, std::uint32_t rate, std::uint16_t channels,
                    std::size_t max_samples, std::string& error) = 0;
  /** Submit complete interleaved float32 frames; returns false if closed or write failed. */
  virtual bool write(std::span<const float> samples) noexcept = 0;
  /** Pause output without closing the device when supported by the backend. */
  virtual bool pause() noexcept = 0;
  /** Resume a paused stream without reopening the device. */
  virtual bool resume() noexcept = 0;
  /** Stop and close native output; safe to call repeatedly. */
  virtual void close() noexcept = 0;
  /** Return whether the backend currently holds an open stream. */
  virtual bool is_open() const noexcept = 0;
};

/** Create the PipeWire playback backend, or null when PipeWire support is not compiled in. */
std::unique_ptr<PlaybackBackend> make_pipewire_playback_backend();
/** Create the PulseAudio playback backend, or null when PulseAudio support is not compiled in. */
std::unique_ptr<PlaybackBackend> make_pulseaudio_playback_backend();
/** Create the ALSA playback backend, or null when ALSA support is not compiled in. */
std::unique_ptr<PlaybackBackend> make_alsa_playback_backend();

/** Return the ordered list of Linux playback backends compiled into this build. */
std::vector<PlaybackBackendKind> available_playback_backends();

/** Create a Linux playback backend. ``auto_select`` honors ``BEATGLASS_AUDIO_BACKEND`` when set
 * and otherwise selects the first available backend in PipeWire -> PulseAudio -> ALSA order. */
std::unique_ptr<PlaybackBackend> make_playback_backend(
    PlaybackBackendKind preferred = PlaybackBackendKind::auto_select);

/** Enumerate output devices across available Linux backends (or one explicit backend),
 * assigning contiguous session-local integer IDs starting at zero. ``auto_select`` honors
 * ``BEATGLASS_AUDIO_BACKEND`` when set to a specific backend. */
std::vector<PlaybackDevice> enumerate_linux_playback_devices(
    PlaybackBackendKind preferred = PlaybackBackendKind::auto_select);
} // namespace beatglass::linux_audio
