#include "platform/audio_backends.hpp"
#include "platform/windows_endpoints.hpp"

namespace beatglass::platform {
EndpointSnapshot discover_endpoints(std::chrono::milliseconds) {
  const auto result = beatglass::windows::enumerate_render_endpoints();
  EndpointSnapshot snap;
  snap.error = result.error;
  snap.endpoints.reserve(result.endpoints.size());
  for (const auto& ep : result.endpoints) {
    snap.endpoints.push_back(EndpointInfo{ep.id, ep.name, ep.id, 48000, 2, ep.is_default});
  }
  return snap;
}

std::unique_ptr<EndpointWatcher> make_endpoint_watcher() { return nullptr; }
} // namespace beatglass::platform
