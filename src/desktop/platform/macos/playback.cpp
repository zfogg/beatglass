#include "platform/audio_backends.hpp"

namespace beatglass::platform {
std::vector<PlaybackDeviceInfo> enumerate_playback_devices() { return {}; }
std::unique_ptr<PlaybackDriver> make_playback_driver() { return nullptr; }
} // namespace beatglass::platform
