#pragma once
#ifdef _WIN32
#include <windows.h>
#include "beatglass/capture/playback_pcm_queue.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
namespace beatglass::windows {
/** Worker-owned waveOut PCM16 writer with two preallocated completion buffers. */
class WaveOutPlayback final {
public:
  WaveOutPlayback() = default;
  ~WaveOutPlayback();
  WaveOutPlayback(const WaveOutPlayback&) = delete;
  /** Open the default output at the source format; allocates fixed buffers. */
  bool open(std::uint32_t sample_rate, std::uint16_t channels, std::size_t max_samples, std::string& error);
  /** Open an explicit waveOut device id; WAVE_MAPPER selects the default. */
  bool open_device(UINT device_id, std::uint32_t sample_rate, std::uint16_t channels, std::size_t max_samples, std::string& error);
  /** Convert and submit one interleaved float block; worker thread only. */
  bool submit(std::span<const float> samples) noexcept;
  /** Drain one queued block into storage and submit it to waveOut. */
  bool render_queue(PlaybackPcmQueue& queue, std::span<float> storage) noexcept;
  /** Pause the open waveOut device via ``waveOutPause``. */
  bool pause() noexcept;
  /** Resume a paused waveOut device via ``waveOutRestart``. */
  bool resume() noexcept;
  /** Stop, reset and release the device; safe to call repeatedly. */
  void stop() noexcept;
  bool running() const noexcept { return handle_ != nullptr; }
private:
  struct Buffer { WAVEHDR header{}; std::unique_ptr<short[]> pcm; std::atomic<bool> free{true}; };
  static void CALLBACK callback(HWAVEOUT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR);
  HWAVEOUT handle_{}; std::uint16_t channels_{}; std::size_t max_samples_{}; Buffer buffers_[2];
};
}
#endif
