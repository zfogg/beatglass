#include "platform/audio_backends.hpp"

namespace beatglass::platform {
std::unique_ptr<CaptureBackend> make_capture_backend() { return nullptr; }
} // namespace beatglass::platform
