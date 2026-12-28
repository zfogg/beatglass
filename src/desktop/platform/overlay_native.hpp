#pragma once
#include <QRect>
#include <QString>
#include <memory>

class QQuickWindow;
class QScreen;

namespace beatglass::platform {
/** Detected native overlay backend category. */
enum class OverlayBackendKind {
  unavailable,
  windows_win32,
  macos_appkit,
  linux_x11,
  linux_wayland_layer_shell,
  linux_wayland_fallback,
};

/** Runtime-probed native overlay capabilities for the active desktop session. */
struct OverlayCapabilities {
  OverlayBackendKind backend{OverlayBackendKind::unavailable};
  bool available{false};
  bool click_through_supported{false};
  bool positioning_supported{false};
  QString backend_name{QStringLiteral("Unavailable")};
  QString diagnostic;
};

/** Per-OS GUI-thread native overlay operations hook (compiled per-OS by CMake).
 * Implementations never own the Qt window; a false return means native setup failed. */
class OverlayNative {
public:
  virtual ~OverlayNative() = default;
  /** Probe the active window system / compositor capabilities for ``window``. */
  virtual OverlayCapabilities probe(QQuickWindow* window) = 0;
  /** Apply native window flags, placement/layer-shell hints, and input-transparency state. */
  virtual bool apply(QQuickWindow* window, bool clickThrough,
                     QScreen* screen, const QRect& geometry) = 0;
  /** Optional native interactive drag start (returns false to fall back to ``startSystemMove``). */
  virtual bool beginDrag(QQuickWindow*) { return false; }
  /** Optional drag polling step; return false when the native drag has ended (e.g. button release). */
  virtual bool dragToCursor(QQuickWindow*) { return false; }
  /** End any native drag state. */
  virtual void endDrag() {}
  /** Clear adapter-side state after the overlay window is hidden or destroyed. */
  virtual void reset() noexcept {}
};

/** Create the active OS native overlay hook (compiled per-OS by CMake). */
std::unique_ptr<OverlayNative> make_overlay_native();
} // namespace beatglass::platform
