#include "platform/overlay_native.hpp"
#include "platform/macos_overlay.hpp"
#include <QQuickWindow>
#include <memory>

namespace beatglass::platform {
namespace {
class MacOverlayNativeAdapter final : public OverlayNative {
public:
  MacOverlayNativeAdapter() : inner_(beatglass::macos::makeOverlayNative()) {}

  OverlayCapabilities probe(QQuickWindow*) override {
    OverlayCapabilities caps;
    caps.backend = OverlayBackendKind::macos_appkit;
    caps.available = static_cast<bool>(inner_);
    caps.click_through_supported = static_cast<bool>(inner_);
    caps.positioning_supported = static_cast<bool>(inner_);
    caps.backend_name = QStringLiteral("AppKit");
    return caps;
  }

  bool apply(QQuickWindow* window, bool clickThrough, QScreen*, const QRect&) override {
    return inner_ && inner_->apply(window, clickThrough);
  }

  void reset() noexcept override {
    if (inner_) inner_->reset();
  }

private:
  std::unique_ptr<beatglass::macos::OverlayNative> inner_;
};
} // namespace

std::unique_ptr<OverlayNative> make_overlay_native() {
  return std::make_unique<MacOverlayNativeAdapter>();
}
} // namespace beatglass::platform
