#include "platform/audio_backends.hpp"
#include "beatglass/capture/coreaudio_internal.hpp"
#include <cstddef>

namespace beatglass::platform {
EndpointSnapshot discover_endpoints(std::chrono::milliseconds) {
  std::string err;
  const auto outputs = beatglass::coreaudio::enumerate_outputs(err);
  EndpointSnapshot snap;
  snap.error = err;
  snap.endpoints.reserve(outputs.size());
  // beatglass::coreaudio::enumerate_outputs() rotates the system default output to index 0.
  for (std::size_t i = 0; i < outputs.size(); ++i) {
    const auto& src = outputs[i];
    snap.endpoints.push_back(EndpointInfo{src.id, src.name, src.id, 48000, 2, i == 0});
  }
  return snap;
}

std::unique_ptr<EndpointWatcher> make_endpoint_watcher() { return nullptr; }
} // namespace beatglass::platform
