#include "audio/playback_session.hpp"
#include <utility>

namespace beatglass::desktop {
PlatformPlaybackSession::PlatformPlaybackSession(DriverFactory driver_factory)
    : driver_factory_(driver_factory
                          ? std::move(driver_factory)
                          : DriverFactory{[] {
                              return beatglass::platform::make_playback_driver();
                            }}) {}

PlatformPlaybackSession::~PlatformPlaybackSession() { stop(); }

std::string PlatformPlaybackSession::active_backend_name() const {
  return driver_ && driver_->is_open() ? driver_->backend_name() : std::string{};
}

bool PlatformPlaybackSession::start(std::uint32_t rate, std::uint16_t channels,
                                    std::size_t max_samples, std::uint64_t epoch,
                                    std::string& error) {
  return start_device(-1, rate, channels, max_samples, epoch, error);
}

bool PlatformPlaybackSession::start_device(int device_id, std::uint32_t rate,
                                           std::uint16_t channels, std::size_t max_samples,
                                           std::uint64_t epoch, std::string& error) {
  if (!rate || !channels || !max_samples || !epoch) {
    error = "Invalid native playback format";
    return false;
  }
  if (max_samples > 4096) {
    error = "Playback block exceeds bounded queue capacity";
    return false;
  }
  stop();
  auto driver = driver_factory_ ? driver_factory_() : nullptr;
  if (!driver) {
    error = "Native playback is unavailable in this build";
    return false;
  }
  if (!driver->open(device_id, rate, channels, max_samples, error)) {
    return false;
  }
  if (!session_.start(epoch)) {
    driver->close();
    error = "Could not start playback session";
    return false;
  }
  driver_ = std::move(driver);
  return true;
}

bool PlatformPlaybackSession::pause() noexcept {
  if (!session_.pause()) return false;
  if (driver_ && driver_->is_open() && !driver_->pause()) {
    (void)session_.resume();
    return false;
  }
  return true;
}

bool PlatformPlaybackSession::resume() noexcept {
  if (!session_.resume()) return false;
  if (driver_ && driver_->is_open() && !driver_->resume()) {
    (void)session_.pause();
    return false;
  }
  return true;
}

void PlatformPlaybackSession::stop() noexcept {
  session_.stop();
  float discard[4096];
  AudioBlock dropped{};
  while (queue_.pop(discard, dropped)) {}
  if (driver_) {
    driver_->close();
    driver_.reset();
  }
}

bool PlatformPlaybackSession::submit(const AudioBlock& block) noexcept {
  if (session_.state() != PlaybackState::playing || !driver_ || !driver_->is_open()) return false;
  return queue_.push(block);
}

bool PlatformPlaybackSession::render(std::span<float> storage) noexcept {
  if (session_.state() != PlaybackState::playing || !driver_ || !driver_->is_open()) return false;
  AudioBlock block{};
  if (!queue_.pop(storage, block)) return false;
  return driver_->write(block.samples);
}
} // namespace beatglass::desktop
