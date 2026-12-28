#include "platform/overlay_native.hpp"
#include <QQuickWindow>
#include <QScreen>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace beatglass::platform {
namespace {
class Win32OverlayNative final : public OverlayNative {
public:
  OverlayCapabilities probe(QQuickWindow*) override {
    OverlayCapabilities caps;
    caps.backend = OverlayBackendKind::windows_win32;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("Win32");
    return caps;
  }

  bool apply(QQuickWindow* window, bool clickThrough, QScreen*, const QRect&) override {
    if (!window) return false;
    auto flags = window->flags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool;
    flags.setFlag(Qt::WindowTransparentForInput, clickThrough);
    if (window->color() != Qt::transparent) window->setColor(Qt::transparent);
    if (window->flags() != flags) {
      const bool visible = window->isVisible();
      window->setFlags(flags);
      if (visible && !window->isVisible()) window->show();
    }
    return true;
  }

  bool beginDrag(QQuickWindow* window) override {
    if (!window) return false;
    POINT cursor{};
    RECT bounds{};
    if (!GetCursorPos(&cursor) || !GetWindowRect(reinterpret_cast<HWND>(window->winId()), &bounds)) {
      return false;
    }
    cursor_x_ = cursor.x;
    cursor_y_ = cursor.y;
    window_x_ = bounds.left;
    window_y_ = bounds.top;
    return true;
  }

  bool dragToCursor(QQuickWindow* window) override {
    if (!window) return false;
    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) return false;
    POINT cursor{};
    if (!GetCursorPos(&cursor)) return false;
    SetWindowPos(reinterpret_cast<HWND>(window->winId()), nullptr,
                 window_x_ + cursor.x - cursor_x_, window_y_ + cursor.y - cursor_y_,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    return true;
  }

private:
  long cursor_x_{}, cursor_y_{}, window_x_{}, window_y_{};
};
} // namespace

std::unique_ptr<OverlayNative> make_overlay_native() {
  return std::make_unique<Win32OverlayNative>();
}
} // namespace beatglass::platform
