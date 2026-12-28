#include "platform/overlay_native.hpp"
#include <QGuiApplication>
#include <QMargins>
#include <QPointer>
#include <QQuickWindow>
#include <QScreen>
#include <QtGlobal>
#include <algorithm>
#include <cstring>

#if defined(BEATGLASS_HAS_XCB_SHAPE)
#include <xcb/shape.h>
#include <xcb/xcb.h>
#endif

#if defined(BEATGLASS_HAS_WAYLAND_CLIENT)
#include <wayland-client.h>
#endif

#if defined(BEATGLASS_HAS_LAYER_SHELL_QT)
#include <LayerShellQt/Window>
#endif

namespace beatglass::platform {
namespace {
#if defined(BEATGLASS_HAS_WAYLAND_CLIENT)
bool probe_wayland_layer_shell_protocol() {
  struct Probe {
    bool has_layer_shell{false};
  } probe;
  static const wl_registry_listener kListener = {
      [](void* data, wl_registry*, uint32_t, const char* interface, uint32_t) {
        if (interface && std::strcmp(interface, "zwlr_layer_shell_v1") == 0) {
          static_cast<Probe*>(data)->has_layer_shell = true;
        }
      },
      [](void*, wl_registry*, uint32_t) {},
  };

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0) && QT_CONFIG(wayland)
  auto* wayland_app = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>() : nullptr;
  if (wayland_app) {
    wl_display* display = wayland_app->display();
    if (!display) return false;
    // Use a private wl_event_queue so probing never dispatches Qt's main Wayland queue re-entrantly.
    wl_event_queue* queue = wl_display_create_queue(display);
    if (!queue) return false;
    auto* wrapper = reinterpret_cast<wl_display*>(wl_proxy_create_wrapper(display));
    if (!wrapper) {
      wl_event_queue_destroy(queue);
      return false;
    }
    wl_proxy_set_queue(reinterpret_cast<wl_proxy*>(wrapper), queue);
    wl_registry* registry = wl_display_get_registry(wrapper);
    if (registry) {
      wl_registry_add_listener(registry, &kListener, &probe);
      wl_display_roundtrip_queue(display, queue);
      wl_registry_destroy(registry);
    }
    wl_proxy_wrapper_destroy(wrapper);
    wl_event_queue_destroy(queue);
    return probe.has_layer_shell;
  }
#endif

  // Fallback for Qt < 6.5 (e.g. Ubuntu 24.04 Qt 6.4.2) where QWaylandApplication is unavailable:
  // open an isolated read-only client connection on its own display/queue.
  wl_display* display = wl_display_connect(nullptr);
  if (!display) return false;
  wl_registry* registry = wl_display_get_registry(display);
  if (registry) {
    wl_registry_add_listener(registry, &kListener, &probe);
    wl_display_roundtrip(display);
    wl_registry_destroy(registry);
  }
  wl_display_disconnect(display);
  return probe.has_layer_shell;
}
#endif

class LinuxOverlayNative final : public OverlayNative {
public:
  OverlayCapabilities probe(QQuickWindow*) override {
    OverlayCapabilities caps;
    if (!qGuiApp) {
      caps.diagnostic = QStringLiteral("No QGuiApplication instance");
      return caps;
    }
    const QString platform = qGuiApp->platformName();
    if (platform == QStringLiteral("xcb")) {
      caps.backend = OverlayBackendKind::linux_x11;
      caps.available = true;
      caps.click_through_supported = true;
      caps.positioning_supported = true;
      caps.backend_name = QStringLiteral("X11");
      cached_ = caps;
      return caps;
    }
    if (platform.startsWith(QStringLiteral("wayland"))) {
      bool compositor_supports_layer_shell = false;
#if defined(BEATGLASS_HAS_WAYLAND_CLIENT)
      compositor_supports_layer_shell = probe_wayland_layer_shell_protocol();
#endif
#if defined(BEATGLASS_HAS_LAYER_SHELL_QT)
      if (compositor_supports_layer_shell) {
        caps.backend = OverlayBackendKind::linux_wayland_layer_shell;
        caps.available = true;
        caps.click_through_supported = true;
        caps.positioning_supported = true;
        caps.backend_name = QStringLiteral("Wayland (layer-shell)");
        cached_ = caps;
        return caps;
      }
#endif
      caps.backend = OverlayBackendKind::linux_wayland_fallback;
      caps.available = false;
      caps.click_through_supported = false;
      caps.positioning_supported = false;
      caps.backend_name = QStringLiteral("Wayland (compact fallback)");
      caps.diagnostic = compositor_supports_layer_shell
                            ? QStringLiteral("Wayland compositor supports layer-shell, but LayerShellQt is not linked in this build; using compact control-window fallback.")
                            : QStringLiteral("Active Wayland compositor does not advertise zwlr_layer_shell_v1 (for example GNOME Mutter); using compact control-window fallback.");
      cached_ = caps;
      return caps;
    }
    caps.backend = OverlayBackendKind::unavailable;
    caps.backend_name = QStringLiteral("Unavailable (") + platform + QStringLiteral(")");
    caps.diagnostic = QStringLiteral("Native Linux overlay requires X11 or Wayland layer-shell; platform is ") + platform;
    cached_ = caps;
    return caps;
  }

  bool apply(QQuickWindow* window, bool clickThrough,
             QScreen* screen, const QRect& geometry) override {
    if (!window || !cached_.available) return false;
    auto flags = window->flags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool;
    flags.setFlag(Qt::WindowTransparentForInput, clickThrough);
    if (window->color() != Qt::transparent) window->setColor(Qt::transparent);

    if (cached_.backend == OverlayBackendKind::linux_x11) {
      if (window->flags() != flags) {
        const bool was_visible = window->isVisible();
        window->setFlags(flags);
        if (was_visible && !window->isVisible()) window->show();
      }
#if defined(BEATGLASS_HAS_XCB_SHAPE) && QT_CONFIG(xcb)
      if (auto* x11 = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr) {
        if (xcb_connection_t* conn = x11->connection()) {
          const auto wid = static_cast<xcb_window_t>(window->winId());
          if (wid != 0) {
            if (clickThrough) {
              xcb_shape_rectangles(conn, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT,
                                   XCB_CLIP_ORDERING_UNSORTED, wid, 0, 0, 0, nullptr);
            } else {
              xcb_shape_mask(conn, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT, wid, 0, 0, XCB_PIXMAP_NONE);
            }
            xcb_flush(conn);
          }
        }
      }
#endif
      return true;
    }

#if defined(BEATGLASS_HAS_LAYER_SHELL_QT)
    if (cached_.backend == OverlayBackendKind::linux_wayland_layer_shell) {
      // zwlr_layer_shell_v1 binds wl_output at get_layer_surface creation time; when moving a
      // visible layer surface to a different QScreen, destroy and remap it so KWin rebinds wl_output.
      const bool screen_changed = screen && last_wayland_screen_ && last_wayland_screen_.data() != screen;
      const bool was_visible = window->isVisible();
      if (screen_changed && was_visible) {
        window->hide();
        window->destroy();
      }
      if (window->flags() != flags) window->setFlags(flags);
      if (screen && window->screen() != screen) window->setScreen(screen);
      if (auto* layer_window = LayerShellQt::Window::get(window)) {
        layer_window->setLayer(LayerShellQt::Window::LayerOverlay);
        layer_window->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer_window->setExclusiveZone(-1);
        layer_window->setScope(QStringLiteral("beatglass-overlay"));
        layer_window->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
        if constexpr (requires(LayerShellQt::Window* lw, QScreen* s) { lw->setScreen(s); }) {
          if (screen) layer_window->setScreen(screen);
        }
        const QRect screen_bounds = screen ? screen->availableGeometry() : QRect{};
        const int left = screen_bounds.isEmpty() ? std::max(0, geometry.left())
                                                 : std::max(0, geometry.left() - screen_bounds.left());
        const int top = screen_bounds.isEmpty() ? std::max(0, geometry.top())
                                                : std::max(0, geometry.top() - screen_bounds.top());
        layer_window->setMargins(QMargins(left, top, 0, 0));
      }
      if (screen) last_wayland_screen_ = screen;
      if (screen_changed && was_visible) {
        window->show();
      }
      return true;
    }
#else
    Q_UNUSED(screen);
    Q_UNUSED(geometry);
#endif
    return false;
  }

  void reset() noexcept override {
    cached_ = OverlayCapabilities{};
    last_wayland_screen_.clear();
  }

private:
  OverlayCapabilities cached_;
  QPointer<QScreen> last_wayland_screen_;
};
} // namespace

std::unique_ptr<OverlayNative> make_overlay_native() {
  return std::make_unique<LinuxOverlayNative>();
}
} // namespace beatglass::platform
