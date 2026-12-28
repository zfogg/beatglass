#include "platform/audio_backends.hpp"
#include "beatglass/capture/coreaudio_internal.hpp"

namespace beatglass::platform {
EndpointSnapshot discover_endpoints(std::chrono::milliseconds) {
  std::string err;
  const auto outputs = beatglass::coreaudio::enumerate_outputs(err);
  EndpointSnapshot snap;
  snap.error = err;
  snap.endpoints.reserve(outputs.size());
  for (const auto& src : outputs) {
    snap.endpoints.push_back(EndpointInfo{src.id, src.name, src.id, 48000, 2, src.is_default});
  }
  return snap;
}

std::unique_ptr<EndpointWatcher> make_endpoint_watcher() { return nullptr; }
} // namespace beatglass::platform
