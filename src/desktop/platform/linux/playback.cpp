#include "platform/audio_backends.hpp"
#include "platform/linux/playback_driver.hpp"
#include "beatglass/capture/linux_playback.hpp"
#include <algorithm>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <utility>

namespace beatglass::platform {
namespace {
using Kind = beatglass::linux_audio::PlaybackBackendKind;

std::optional<Kind> explicit_env_backend_for(const std::vector<Kind>& available) {
  if (const char* env = std::getenv("BEATGLASS_AUDIO_BACKEND"); env && *env) {
    if (const auto parsed = beatglass::linux_audio::parse_backend_name(env);
        parsed && *parsed != Kind::auto_select) {
      if (std::find(available.begin(), available.end(), *parsed) != available.end()) {
        return parsed;
      }
    }
  }
  return std::nullopt;
}

std::optional<Kind> explicit_env_backend() {
  return explicit_env_backend_for(beatglass::linux_audio::available_playback_backends());
}

struct DeviceSnapshot {
  std::optional<Kind> filter;
  std::vector<beatglass::linux_audio::PlaybackDevice> devices;
};

std::mutex g_snapshot_mutex;
DeviceSnapshot g_last_snapshot;
bool g_has_snapshot = false;

std::vector<beatglass::linux_audio::PlaybackDevice> refresh_linux_devices() {
  const auto filter = explicit_env_backend();
  auto devices = beatglass::linux_audio::enumerate_linux_playback_devices(Kind::auto_select);
  {
    std::lock_guard<std::mutex> lock(g_snapshot_mutex);
    g_last_snapshot.filter = filter;
    g_last_snapshot.devices = devices;
    g_has_snapshot = true;
  }
  return devices;
}

linux_detail::LinuxPlaybackHooks default_linux_hooks() {
  linux_detail::LinuxPlaybackHooks hooks;
  hooks.available_backends = []() {
    return beatglass::linux_audio::available_playback_backends();
  };
  hooks.make_backend = [](Kind kind) {
    return beatglass::linux_audio::make_playback_backend(kind);
  };
  hooks.enumerate_devices = [](Kind preferred) {
    return beatglass::linux_audio::enumerate_linux_playback_devices(preferred);
  };
  hooks.env_backend = []() { return explicit_env_backend(); };
  return hooks;
}

class LinuxPlaybackDriver final : public PlaybackDriver {
public:
  LinuxPlaybackDriver() : hooks_(default_linux_hooks()), use_global_snapshot_(true) {}

  LinuxPlaybackDriver(
      linux_detail::LinuxPlaybackHooks hooks,
      std::optional<std::vector<beatglass::linux_audio::PlaybackDevice>> initial_snapshot,
      std::optional<Kind> snapshot_filter)
      : hooks_(std::move(hooks)),
        use_global_snapshot_(false),
        local_snapshot_(std::move(initial_snapshot)),
        local_snapshot_filter_(snapshot_filter) {
    if (!hooks_.available_backends) {
      hooks_.available_backends = []() {
        return beatglass::linux_audio::available_playback_backends();
      };
    }
    if (!hooks_.make_backend) {
      hooks_.make_backend = [](Kind kind) {
        return beatglass::linux_audio::make_playback_backend(kind);
      };
    }
    if (!hooks_.enumerate_devices) {
      hooks_.enumerate_devices = [](Kind preferred) {
        return beatglass::linux_audio::enumerate_linux_playback_devices(preferred);
      };
    }
    if (!hooks_.env_backend) {
      hooks_.env_backend = [avail = hooks_.available_backends]() {
        return explicit_env_backend_for(avail());
      };
    }
  }

  ~LinuxPlaybackDriver() override { close(); }

  std::string backend_name() const override {
    return backend_ && backend_->is_open()
               ? std::string(beatglass::linux_audio::backend_name(backend_->kind()))
               : std::string{};
  }

  bool open(int device_id, std::uint32_t rate, std::uint16_t channels,
            std::size_t max_samples, std::string& error) override {
    close();
    std::string native_id;
    std::vector<Kind> candidates;

    if (device_id >= 0) {
      const auto current_filter = hooks_.env_backend();
      std::optional<beatglass::linux_audio::PlaybackDevice> expected;
      if (use_global_snapshot_) {
        std::lock_guard<std::mutex> lock(g_snapshot_mutex);
        if (g_has_snapshot && g_last_snapshot.filter == current_filter) {
          for (const auto& dev : g_last_snapshot.devices) {
            if (dev.id == device_id) {
              expected = dev;
              break;
            }
          }
        }
      } else if (local_snapshot_ && local_snapshot_filter_ == current_filter) {
        for (const auto& dev : *local_snapshot_) {
          if (dev.id == device_id) {
            expected = dev;
            break;
          }
        }
      }

      const auto live_devices = hooks_.enumerate_devices(Kind::auto_select);
      bool found = false;
      if (expected) {
        for (const auto& dev : live_devices) {
          if (dev.backend == expected->backend && dev.native_id == expected->native_id) {
            native_id = dev.native_id;
            candidates = {dev.backend};
            found = true;
            break;
          }
        }
      } else {
        for (const auto& dev : live_devices) {
          if (dev.id == device_id) {
            native_id = dev.native_id;
            candidates = {dev.backend};
            found = true;
            break;
          }
        }
      }
      if (!found || native_id.empty()) {
        error = "Selected Linux playback device is no longer available";
        return false;
      }
    } else if (const auto preferred = hooks_.env_backend()) {
      candidates = {*preferred};
    } else {
      candidates = hooks_.available_backends();
    }

    std::string last_error;
    for (const auto kind : candidates) {
      auto candidate = hooks_.make_backend(kind);
      if (!candidate) continue;
      std::string err;
      if (candidate->open(native_id, rate, channels, max_samples, err)) {
        if (candidate->is_open()) {
          backend_ = std::move(candidate);
          error.clear();
          return true;
        }
        candidate->close();
        if (err.empty()) {
          err = "Playback stream closed before becoming ready";
        }
      } else {
        candidate->close();
      }
      if (!err.empty()) {
        if (!last_error.empty()) last_error += "; ";
        last_error += std::string(beatglass::linux_audio::backend_name(kind)) + ": " + err;
      }
    }
    error = last_error.empty() ? "No Linux audio playback backend is available" : last_error;
    return false;
  }

  bool write(std::span<const float> samples) noexcept override {
    return backend_ && backend_->write(samples);
  }

  bool pause() noexcept override { return backend_ && backend_->pause(); }
  bool resume() noexcept override { return backend_ && backend_->resume(); }
  void close() noexcept override {
    if (backend_) {
      backend_->close();
      backend_.reset();
    }
  }
  bool is_open() const noexcept override { return backend_ && backend_->is_open(); }

private:
  linux_detail::LinuxPlaybackHooks hooks_;
  bool use_global_snapshot_{true};
  std::optional<std::vector<beatglass::linux_audio::PlaybackDevice>> local_snapshot_;
  std::optional<Kind> local_snapshot_filter_;
  std::unique_ptr<beatglass::linux_audio::PlaybackBackend> backend_;
};
} // namespace

namespace linux_detail {
std::unique_ptr<PlaybackDriver> make_linux_playback_driver(
    LinuxPlaybackHooks hooks,
    std::optional<std::vector<beatglass::linux_audio::PlaybackDevice>> initial_snapshot,
    std::optional<beatglass::linux_audio::PlaybackBackendKind> snapshot_filter) {
  return std::make_unique<LinuxPlaybackDriver>(
      std::move(hooks), std::move(initial_snapshot), snapshot_filter);
}
} // namespace linux_detail

std::vector<PlaybackDeviceInfo> enumerate_playback_devices() {
  std::vector<PlaybackDeviceInfo> out;
  const auto devices = refresh_linux_devices();
  out.reserve(devices.size());
  for (const auto& dev : devices) {
    out.push_back(PlaybackDeviceInfo{
        dev.id,
        beatglass::linux_audio::backend_name(dev.backend),
        dev.native_id,
        dev.name,
        dev.is_default,
    });
  }
  return out;
}

std::unique_ptr<PlaybackDriver> make_playback_driver() {
  return std::make_unique<LinuxPlaybackDriver>();
}
} // namespace beatglass::platform
