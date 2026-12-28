#include "linux_playback_session.hpp"
#include <utility>

namespace beatglass::linux_platform {
namespace {
std::vector<beatglass::linux_audio::PlaybackBackendKind> fallback_order(
    beatglass::linux_audio::PlaybackBackendKind requested) {
  using Kind = beatglass::linux_audio::PlaybackBackendKind;
  if (requested != Kind::auto_select) return {requested};
  return {Kind::pipewire, Kind::pulseaudio, Kind::alsa};
}
} // namespace

LinuxPlaybackSession::LinuxPlaybackSession(BackendFactory factory, DeviceEnumerator enumerator)
    : factory_(factory ? std::move(factory)
                       : BackendFactory{[](beatglass::linux_audio::PlaybackBackendKind kind) {
                           return beatglass::linux_audio::make_playback_backend(kind);
                         }}),
      enumerator_(enumerator
                      ? std::move(enumerator)
                      : DeviceEnumerator{[](beatglass::linux_audio::PlaybackBackendKind kind) {
                          return beatglass::linux_audio::enumerate_linux_playback_devices(kind);
                        }}) {}

LinuxPlaybackSession::~LinuxPlaybackSession() { stop(); }

void LinuxPlaybackSession::set_preferred_backend(
    beatglass::linux_audio::PlaybackBackendKind preferred) noexcept {
  preferred_ = preferred;
}

beatglass::linux_audio::PlaybackBackendKind LinuxPlaybackSession::active_backend() const noexcept {
  return output_ && output_->is_open()
             ? output_->kind()
             : beatglass::linux_audio::PlaybackBackendKind::auto_select;
}

std::vector<beatglass::linux_audio::PlaybackDevice> LinuxPlaybackSession::enumerate_devices() const {
  return enumerator_ ? enumerator_(preferred_) : std::vector<beatglass::linux_audio::PlaybackDevice>{};
}

bool LinuxPlaybackSession::open_with_fallback(
    const std::string& native_id,
    beatglass::linux_audio::PlaybackBackendKind explicit_kind,
    std::uint32_t rate, std::uint16_t channels,
    std::size_t max_samples, std::string& error) {
  std::string last_error;
  for (const auto kind : fallback_order(explicit_kind)) {
    auto candidate = factory_ ? factory_(kind) : nullptr;
    if (!candidate) continue;
    std::string candidate_error;
    if (candidate->open(native_id, rate, channels, max_samples, candidate_error)) {
      output_ = std::move(candidate);
      error.clear();
      return true;
    }
    if (!candidate_error.empty()) {
      if (!last_error.empty()) last_error += "; ";
      last_error += std::string(beatglass::linux_audio::backend_name(kind)) + ": " + candidate_error;
    }
  }
  error = last_error.empty() ? "No Linux audio playback backend is available" : last_error;
  return false;
}

bool LinuxPlaybackSession::start(std::uint32_t rate, std::uint16_t channels,
                                 std::size_t max_samples, std::uint64_t epoch,
                                 std::string& error) {
  return start_device(-1, rate, channels, max_samples, epoch, error);
}

bool LinuxPlaybackSession::start_device(int device_id, std::uint32_t rate, std::uint16_t channels,
                                        std::size_t max_samples, std::uint64_t epoch,
                                        std::string& error) {
  if (!rate || !channels || !max_samples || !epoch) {
    error = "Invalid playback start parameters";
    return false;
  }
  stop();
  std::string native_id;
  auto target_backend = preferred_;
  if (device_id >= 0) {
    const auto devices = enumerate_devices();
    bool found = false;
    for (const auto& device : devices) {
      if (device.id == device_id) {
        native_id = device.native_id;
        target_backend = device.backend;
        found = true;
        break;
      }
    }
    if (!found) {
      error = "Selected Linux playback device is no longer available";
      return false;
    }
  }
  if (!open_with_fallback(native_id, target_backend, rate, channels, max_samples, error)) {
    return false;
  }
  if (!session_.start(epoch)) {
    if (output_) output_->close();
    output_.reset();
    error = "Could not start playback session";
    return false;
  }
  return true;
}

bool LinuxPlaybackSession::pause() noexcept {
  if (!session_.pause()) return false;
  if (output_ && output_->is_open()) {
    return output_->pause();
  }
  return true;
}

bool LinuxPlaybackSession::resume() noexcept {
  if (!session_.resume()) return false;
  if (output_ && output_->is_open()) {
    return output_->resume();
  }
  return true;
}

void LinuxPlaybackSession::stop() noexcept {
  session_.stop();
  float discard[4096];
  AudioBlock dropped{};
  while (queue_.pop(discard, dropped)) {}
  if (output_) {
    output_->close();
    output_.reset();
  }
}

bool LinuxPlaybackSession::submit(const AudioBlock& block) noexcept {
  if (session_.state() != PlaybackState::playing || !output_ || !output_->is_open()) return false;
  return queue_.push(block);
}

bool LinuxPlaybackSession::render(std::span<float> storage) noexcept {
  if (session_.state() != PlaybackState::playing || !output_ || !output_->is_open()) return false;
  AudioBlock block{};
  if (!queue_.pop(storage, block)) return false;
  return output_->write(block.samples);
}
} // namespace beatglass::linux_platform
