#include "beatglass/capture/linux_playback.hpp"
#if defined(BEATGLASS_HAS_ALSA)
#include <alsa/asoundlib.h>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace beatglass::linux_audio {
namespace {
std::string sanitize_description(const char* desc, const std::string& fallback) {
  if (!desc || !*desc) return fallback;
  std::string out(desc);
  for (char& ch : out) {
    if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
  }
  return out;
}

class AlsaPlaybackBackend final : public PlaybackBackend {
public:
  ~AlsaPlaybackBackend() override { close(); }

  PlaybackBackendKind kind() const noexcept override { return PlaybackBackendKind::alsa; }

  std::vector<PlaybackDevice> enumerate_devices() const override {
    std::vector<PlaybackDevice> devices;
    void** hints = nullptr;
    if (snd_device_name_hint(-1, "pcm", &hints) != 0 || !hints) return devices;
    for (void** it = hints; *it != nullptr; ++it) {
      char* name = snd_device_name_get_hint(*it, "NAME");
      char* desc = snd_device_name_get_hint(*it, "DESC");
      char* ioid = snd_device_name_get_hint(*it, "IOID");
      const bool is_output = (!ioid || std::strcmp(ioid, "Output") == 0);
      if (is_output && name && *name && std::strcmp(name, "null") != 0) {
        const std::string native_id(name);
        const bool is_default = (native_id == "default");
        devices.push_back(PlaybackDevice{
            static_cast<int>(devices.size()),
            PlaybackBackendKind::alsa,
            native_id,
            sanitize_description(desc, native_id),
            is_default,
        });
      }
      if (name) std::free(name);
      if (desc) std::free(desc);
      if (ioid) std::free(ioid);
    }
    snd_device_name_free_hint(hints);
    return devices;
  }

  bool open(const std::string& native_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    if (!rate || !channels || !max_samples) {
      error = "Invalid ALSA playback format";
      return false;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string device = native_id.empty() ? "default" : native_id;
    int rc = snd_pcm_open(&pcm_, device.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
    if (rc < 0 || !pcm_) {
      error = std::string("ALSA snd_pcm_open failed: ") + snd_strerror(rc);
      pcm_ = nullptr;
      return false;
    }
    // 50 ms target latency with ALSA soft resampling enabled for wide device compatibility.
    rc = snd_pcm_set_params(pcm_, SND_PCM_FORMAT_FLOAT, SND_PCM_ACCESS_RW_INTERLEAVED,
                            channels, rate, 1, 50000);
    if (rc < 0) {
      error = std::string("ALSA snd_pcm_set_params failed: ") + snd_strerror(rc);
      snd_pcm_close(pcm_);
      pcm_ = nullptr;
      return false;
    }
    can_hw_pause_ = false;
    snd_pcm_hw_params_t* hw = nullptr;
    snd_pcm_hw_params_alloca(&hw);
    if (snd_pcm_hw_params_current(pcm_, hw) == 0) {
      can_hw_pause_ = (snd_pcm_hw_params_can_pause(hw) != 0);
    }
    channels_ = channels;
    paused_ = false;
    open_.store(true, std::memory_order_release);
    error.clear();
    return true;
  }

  bool write(std::span<const float> samples) noexcept override {
    if (samples.empty()) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!open_.load(std::memory_order_acquire) || !pcm_ || paused_ || !channels_ ||
        samples.size() % channels_ != 0) {
      return false;
    }
    const snd_pcm_uframes_t total_frames = samples.size() / channels_;
    snd_pcm_uframes_t written = 0;
    int zero_retries = 0;
    while (written < total_frames) {
      const float* ptr = samples.data() + written * channels_;
      snd_pcm_sframes_t rc = snd_pcm_writei(pcm_, ptr, total_frames - written);
      if (rc < 0) {
        rc = snd_pcm_recover(pcm_, static_cast<int>(rc), 1);
        if (rc < 0) {
          open_.store(false, std::memory_order_release);
          return false;
        }
        continue;
      }
      if (rc == 0) {
        if (++zero_retries > 3) return false;
        const int wait_rc = snd_pcm_wait(pcm_, 100);
        if (wait_rc < 0) {
          const int rec = snd_pcm_recover(pcm_, wait_rc, 1);
          if (rec < 0) {
            open_.store(false, std::memory_order_release);
            return false;
          }
          continue;
        }
        if (wait_rc == 0) return false;
        continue;
      }
      zero_retries = 0;
      written += static_cast<snd_pcm_uframes_t>(rc);
    }
    return true;
  }

  bool pause() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!pcm_ || !open_.load(std::memory_order_acquire)) return false;
    if (paused_) return true;
    int rc = 0;
    if (can_hw_pause_) {
      rc = snd_pcm_pause(pcm_, 1);
      if (rc < 0) {
        // Some ALSA plugins (such as pipewire-alsa) advertise hw pause but reject
        // snd_pcm_pause at runtime; fall back to drop/prepare cleanly.
        can_hw_pause_ = false;
        rc = snd_pcm_drop(pcm_);
      }
    } else {
      rc = snd_pcm_drop(pcm_);
    }
    if (rc < 0) return false;
    paused_ = true;
    return true;
  }

  bool resume() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!pcm_ || !open_.load(std::memory_order_acquire)) return false;
    if (!paused_) return true;
    int rc = 0;
    if (can_hw_pause_) {
      rc = snd_pcm_pause(pcm_, 0);
      if (rc < 0) {
        can_hw_pause_ = false;
        rc = snd_pcm_recover(pcm_, rc, 1);
        if (rc < 0) {
          rc = snd_pcm_prepare(pcm_);
        }
      }
    } else {
      rc = snd_pcm_prepare(pcm_);
    }
    if (rc < 0) return false;
    paused_ = false;
    return true;
  }

  void close() noexcept override {
    open_.store(false, std::memory_order_release);
    std::lock_guard<std::mutex> lock(mutex_);
    if (pcm_) {
      snd_pcm_drop(pcm_);
      snd_pcm_close(pcm_);
      pcm_ = nullptr;
    }
    paused_ = false;
    can_hw_pause_ = false;
    channels_ = 0;
  }

  bool is_open() const noexcept override { return open_.load(std::memory_order_acquire); }

private:
  mutable std::mutex mutex_;
  snd_pcm_t* pcm_{};
  std::uint16_t channels_{};
  bool paused_{false};
  bool can_hw_pause_{false};
  std::atomic<bool> open_{false};
};
} // namespace

std::unique_ptr<PlaybackBackend> make_alsa_playback_backend() {
  return std::make_unique<AlsaPlaybackBackend>();
}
} // namespace beatglass::linux_audio
#else
namespace beatglass::linux_audio {
std::unique_ptr<PlaybackBackend> make_alsa_playback_backend() { return nullptr; }
} // namespace beatglass::linux_audio
#endif
