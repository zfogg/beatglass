#include "platform/audio_backends.hpp"
#include <cerrno>
#if defined(BEATGLASS_HAS_PIPEWIRE)
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#endif

namespace beatglass::platform {
#if defined(BEATGLASS_HAS_PIPEWIRE)
namespace {
class PipeWireEndpointWatcher final : public EndpointWatcher {
public:
  bool start(std::function<void()> on_change) override { return watcher_.start(std::move(on_change)); }
  void stop() noexcept override { watcher_.stop(); }
  bool running() const noexcept override { return watcher_.running(); }

private:
  beatglass::pipewire::RegistryWatcher watcher_;
};
} // namespace

EndpointSnapshot discover_endpoints(std::chrono::milliseconds timeout) {
  const auto pw = beatglass::pipewire::discover_sinks(timeout);
  EndpointSnapshot snap;
  snap.error_code = pw.error_code;
  snap.error = pw.error;
  snap.endpoints.reserve(pw.sinks.size());
  for (const auto& sink : pw.sinks) {
    snap.endpoints.push_back(EndpointInfo{
        sink.serial,
        sink.description.empty() ? sink.name : sink.description,
        sink.name,
        sink.sample_rate,
        sink.channels,
        sink.is_default,
    });
  }
  return snap;
}

std::unique_ptr<EndpointWatcher> make_endpoint_watcher() {
  return std::make_unique<PipeWireEndpointWatcher>();
}
#else
EndpointSnapshot discover_endpoints(std::chrono::milliseconds) {
  return EndpointSnapshot{{}, -ENOSYS, "PipeWire support is not enabled in this Linux build"};
}

std::unique_ptr<EndpointWatcher> make_endpoint_watcher() { return nullptr; }
#endif
} // namespace beatglass::platform
