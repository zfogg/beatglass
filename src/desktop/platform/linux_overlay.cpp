#include "linux_overlay.hpp"
#include "windows_overlay_policy.hpp"
#include <QEvent>
#include <QGuiApplication>
#include <QMargins>
#include <QQuickWindow>
#include <QRegion>
#include <QScreen>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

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

namespace beatglass::linux_platform {
namespace {
#if defined(BEATGLASS_HAS_WAYLAND_CLIENT)
bool probe_wayland_layer_shell_protocol() {
  auto* wayland_app = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>() : nullptr;
  if (!wayland_app) return false;
  wl_display* display = wayland_app->display();
  if (!display) return false;
  wl_registry* registry = wl_display_get_registry(display);
  if (!registry) return false;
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
  wl_registry_add_listener(registry, &kListener, &probe);
  wl_display_roundtrip(display);
  wl_registry_destroy(registry);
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
      caps.backend = OverlayBackendKind::x11;
      caps.available = true;
      caps.click_through_supported = true;
      caps.positioning_supported = true;
      caps.backend_name = QStringLiteral("X11");
      caps.diagnostic.clear();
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
        caps.backend = OverlayBackendKind::wayland_layer_shell;
        caps.available = true;
        caps.click_through_supported = true;
        caps.positioning_supported = true;
        caps.backend_name = QStringLiteral("Wayland (layer-shell)");
        caps.diagnostic.clear();
        cached_ = caps;
        return caps;
      }
#endif
      caps.backend = OverlayBackendKind::wayland_fallback;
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
    caps.available = false;
    caps.click_through_supported = false;
    caps.positioning_supported = false;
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
    window->setColor(Qt::transparent);

    if (cached_.backend == OverlayBackendKind::x11) {
      const bool was_visible = window->isVisible();
      window->setFlags(flags);
      window->setMask(clickThrough ? QRegion(0, 0, 0, 0) : QRegion());
#if defined(BEATGLASS_HAS_XCB_SHAPE)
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
      if (was_visible && !window->isVisible()) window->show();
      return true;
    }

#if defined(BEATGLASS_HAS_LAYER_SHELL_QT)
    if (cached_.backend == OverlayBackendKind::wayland_layer_shell) {
      window->setFlags(flags);
      if (screen) window->setScreen(screen);
      if (auto* layer_window = LayerShellQt::Window::get(window)) {
        layer_window->setLayer(LayerShellQt::Window::LayerOverlay);
        layer_window->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer_window->setExclusiveZone(-1);
        layer_window->setScope(QStringLiteral("beatglass-overlay"));
        layer_window->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
        const QRect screen_bounds = screen ? screen->availableGeometry() : QRect{};
        const int left = screen_bounds.isEmpty() ? std::max(0, geometry.left())
                                                 : std::max(0, geometry.left() - screen_bounds.left());
        const int top = screen_bounds.isEmpty() ? std::max(0, geometry.top())
                                                : std::max(0, geometry.top() - screen_bounds.top());
        layer_window->setMargins(QMargins(left, top, 0, 0));
      }
      window->setMask(clickThrough ? QRegion(0, 0, 0, 0) : QRegion());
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
  }

private:
  OverlayCapabilities cached_;
};
} // namespace

std::unique_ptr<OverlayNative> makeOverlayNative() {
  return std::make_unique<LinuxOverlayNative>();
}

OverlayController::OverlayController(std::unique_ptr<OverlayNative> native,
                                     QObject* parent,
                                     std::unique_ptr<QSettings> settings)
    : QObject(parent),
      native_(native ? std::move(native) : makeOverlayNative()),
      settings_(std::move(settings)) {
  save_timer_.setSingleShot(true);
  save_timer_.setInterval(150);
  connect(&save_timer_, &QTimer::timeout, this, &OverlayController::saveSettings);

  screen_timer_.setSingleShot(true);
  screen_timer_.setInterval(0);
  connect(&screen_timer_, &QTimer::timeout, this, [this] {
    if (updating_screens_) return;
    updating_screens_ = true;
    if (overlay_ && available()) keepOnScreen();
    emit screensChanged();
    emit screenNamesChanged();
    updating_screens_ = false;
  });

  if (qGuiApp) {
    for (auto* screen : QGuiApplication::screens()) observeScreen(screen);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this](QScreen* screen) {
      observeScreen(screen);
      scheduleScreenUpdate();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this](QScreen*) {
      scheduleScreenUpdate();
    });
  }
}

OverlayController::~OverlayController() {
  detach();
}

void OverlayController::observeScreen(QScreen* screen) {
  if (!screen) return;
  connect(screen, &QScreen::geometryChanged, this, &OverlayController::scheduleScreenUpdate, Qt::UniqueConnection);
  connect(screen, &QScreen::availableGeometryChanged, this, &OverlayController::scheduleScreenUpdate, Qt::UniqueConnection);
}

void OverlayController::scheduleScreenUpdate() {
  if (!screen_timer_.isActive()) screen_timer_.start();
}

void OverlayController::setCapabilities(OverlayCapabilities next) {
  const bool changed = capabilities_.backend != next.backend ||
                       capabilities_.available != next.available ||
                       capabilities_.click_through_supported != next.click_through_supported ||
                       capabilities_.positioning_supported != next.positioning_supported ||
                       capabilities_.backend_name != next.backend_name ||
                       capabilities_.diagnostic != next.diagnostic;
  capabilities_ = std::move(next);
  if (changed) emit availableChanged();
}

void OverlayController::detach() {
  save_timer_.stop();
  dragging_ = false;
  if (click_through_) {
    click_through_ = false;
    emit clickThroughChanged();
  }
  if (overlay_) {
    overlay_->removeEventFilter(this);
    disconnect(overlay_, nullptr, this, nullptr);
  }
  if (control_) {
    control_->removeEventFilter(this);
    disconnect(control_, nullptr, this, nullptr);
  }
  overlay_ = nullptr;
  control_ = nullptr;
  if (native_) native_->reset();
  setCapabilities(OverlayCapabilities{});
}

bool OverlayController::attach(QQuickWindow* overlay, QWindow* control) {
  detach();
  if (!overlay || !control || overlay == control || !native_) return false;
  overlay_ = overlay;
  control_ = control;

  connect(overlay_, &QObject::destroyed, this, [this] {
    overlay_ = nullptr;
    if (click_through_) {
      click_through_ = false;
      emit clickThroughChanged();
    }
    if (native_) native_->reset();
    setCapabilities(OverlayCapabilities{});
  });
  connect(control_, &QObject::destroyed, this, [this] {
    control_ = nullptr;
    setClickThrough(false);
  });

  overlay_->installEventFilter(this);
  control_->installEventFilter(this);

  connect(overlay_, &QWindow::xChanged, this, [this] { emit geometryChanged(); scheduleSave(); });
  connect(overlay_, &QWindow::yChanged, this, [this] { emit geometryChanged(); scheduleSave(); });
  connect(overlay_, &QWindow::widthChanged, this, [this] { emit geometryChanged(); scheduleSave(); });
  connect(overlay_, &QWindow::heightChanged, this, [this] { emit geometryChanged(); scheduleSave(); });
  connect(overlay_, &QWindow::screenChanged, this, [this](QScreen*) {
    scheduleScreenUpdate();
    emit geometryChanged();
    scheduleSave();
  });

  const auto probed = native_->probe(overlay_);
  setCapabilities(probed);

  if (settings_) {
    restoring_ = true;
    const auto saved_pos = settings_->value(QStringLiteral("overlay/position"));
    if (saved_pos.canConvert<QPoint>()) overlay_->setPosition(saved_pos.toPoint());
    const auto saved_size = settings_->value(QStringLiteral("overlay/size"));
    if (saved_size.canConvert<QSize>()) {
      const QSize size = saved_size.toSize();
      if (size.width() > 0 && size.height() > 0) overlay_->resize(size);
    }
    const QString saved_display = settings_->value(QStringLiteral("overlay/displayName")).toString();
    if (!saved_display.isEmpty()) {
      for (auto* screen : QGuiApplication::screens()) {
        if (screen->name() == saved_display) {
          overlay_->setScreen(screen);
          break;
        }
      }
    }
    bool valid_opacity = false;
    const double op = settings_->value(QStringLiteral("overlay/opacity")).toDouble(&valid_opacity);
    if (valid_opacity && std::isfinite(op)) {
      saved_opacity_ = std::clamp(qreal(op), qreal(0.2), qreal(1.0));
      overlay_->setOpacity(saved_opacity_);
      emit opacityChanged();
    }
    restoring_ = false;
    have_snapshot_ = true;
    saved_geometry_ = overlay_->geometry();
  }

  keepOnScreen();
  emit screensChanged();
  emit screenNamesChanged();
  emit geometryChanged();

  if (!capabilities_.available) return false;
  if (!applyNative()) {
    OverlayCapabilities failed = capabilities_;
    failed.available = false;
    failed.diagnostic = QStringLiteral("Native Linux overlay configuration failed; compact fallback active.");
    setCapabilities(failed);
    return false;
  }
  return true;
}

bool OverlayController::applyNative() {
  if (!overlay_ || !native_ || !capabilities_.available) return false;
  auto* screen = QGuiApplication::screenAt(overlay_->geometry().center());
  if (!screen) screen = overlay_->screen();
  if (!screen) screen = QGuiApplication::primaryScreen();
  return native_->apply(overlay_, click_through_, screen, overlay_->geometry());
}

bool OverlayController::showOverlay() {
  if (!available() || !overlay_) return false;
  keepOnScreen();
  if (!applyNative()) return false;
  overlay_->show();
  return true;
}

bool OverlayController::hideOverlay() {
  setClickThrough(false);
  dragging_ = false;
  if (!overlay_) return false;
  overlay_->hide();
  return true;
}

bool OverlayController::setOpacity(qreal value) {
  if (!overlay_ || !std::isfinite(value)) return false;
  const qreal clamped = std::clamp(value, qreal(0.2), qreal(1.0));
  const bool changed = !qFuzzyCompare(saved_opacity_, clamped) ||
                       !qFuzzyCompare(overlay_->opacity(), clamped);
  saved_opacity_ = clamped;
  overlay_->setOpacity(clamped);
  scheduleSave();
  if (changed) emit opacityChanged();
  return true;
}

qreal OverlayController::opacity() const {
  return overlay_ ? overlay_->opacity() : saved_opacity_;
}

QRect OverlayController::geometry() const {
  return overlay_ ? overlay_->geometry() : QRect{};
}

QString OverlayController::displayName() const {
  if (!overlay_) return QString{};
  auto* screen = QGuiApplication::screenAt(overlay_->geometry().center());
  if (!screen) screen = overlay_->screen();
  return screen ? screen->name() : QString{};
}

bool OverlayController::setClickThrough(bool enabled) {
  if (enabled) {
    if (!available() || !capabilities_.click_through_supported || !overlay_ || !overlay_->isVisible()) {
      return false;
    }
    using beatglass::windows::OverlayControlState;
    const auto control_state = !control_
        ? OverlayControlState::unavailable
        : (control_->isVisible()
               ? (control_->windowState() == Qt::WindowMinimized ? OverlayControlState::minimized
                                                                 : OverlayControlState::visible)
               : OverlayControlState::hidden);
    if (!beatglass::windows::canEnableClickThrough(
            static_cast<bool>(overlay_), overlay_ && control_ && overlay_.data() == control_.data(),
            control_state)) {
      return false;
    }
  }
  const bool previous = click_through_;
  if (enabled) endDrag();
  click_through_ = enabled;
  if (overlay_ && available() && !applyNative()) {
    click_through_ = previous;
    if (!enabled && overlay_) {
      overlay_->hide();
      click_through_ = false;
      if (previous) emit clickThroughChanged();
    }
    return false;
  }
  if (previous != click_through_) emit clickThroughChanged();
  return true;
}

bool OverlayController::clickThrough() const { return click_through_; }

bool OverlayController::available() const {
  return capabilities_.available && overlay_ && control_;
}

void OverlayController::keepOnScreen() {
  if (!overlay_) return;
  auto* screen = QGuiApplication::screenAt(overlay_->geometry().center());
  if (!screen) screen = overlay_->screen();
  if (!screen) screen = QGuiApplication::primaryScreen();
  if (!screen) return;
  const QRect bounds = screen->availableGeometry();
  if (bounds.isEmpty()) return;
  QRect rect = overlay_->geometry();
  if (rect.width() <= 0 || rect.height() <= 0) {
    rect.setSize(QSize(std::min(320, bounds.width()), std::min(140, bounds.height())));
  }
  rect.setSize(rect.size().boundedTo(bounds.size()));
  rect.moveLeft(std::clamp(rect.left(), bounds.left(), bounds.right() - rect.width() + 1));
  rect.moveTop(std::clamp(rect.top(), bounds.top(), bounds.bottom() - rect.height() + 1));
  overlay_->setGeometry(rect);
  saved_geometry_ = rect;
  have_snapshot_ = true;
  if (available()) applyNative();
  scheduleSave();
}

QStringList OverlayController::screenNames() const {
  QStringList names;
  const auto screens = QGuiApplication::screens();
  names.reserve(screens.size());
  for (const auto* screen : screens) {
    names.append(screen->name().isEmpty()
                     ? QStringLiteral("Display %1").arg(names.size() + 1)
                     : screen->name());
  }
  return names;
}

int OverlayController::screenIndex() const {
  if (!overlay_) return -1;
  auto* screen = QGuiApplication::screenAt(overlay_->geometry().center());
  if (!screen) screen = overlay_->screen();
  return QGuiApplication::screens().indexOf(screen);
}

bool OverlayController::moveToScreen(int index) {
  const auto screens = QGuiApplication::screens();
  if (!overlay_ || index < 0 || index >= screens.size()) return false;
  auto* screen = screens.at(index);
  const QRect bounds = screen->availableGeometry();
  if (bounds.isEmpty()) return false;
  const QSize size = overlay_->size().isValid() ? overlay_->size().boundedTo(bounds.size())
                                                : QSize(std::min(320, bounds.width()), std::min(140, bounds.height()));
  overlay_->setScreen(screen);
  overlay_->setGeometry(QRect(bounds.center() - QPoint(size.width() / 2, size.height() / 2), size));
  keepOnScreen();
  emit screensChanged();
  emit screenNamesChanged();
  emit geometryChanged();
  return true;
}

bool OverlayController::resizeOverlay(int width, int height) {
  if (!overlay_ || width <= 0 || height <= 0) return false;
  overlay_->resize(width, height);
  keepOnScreen();
  emit geometryChanged();
  return true;
}

bool OverlayController::beginDrag() {
  if (!available() || !capabilities_.positioning_supported || !overlay_ ||
      !overlay_->isVisible() || click_through_) {
    return false;
  }
  dragging_ = true;
  if (overlay_->startSystemMove()) return true;
  return true;
}

void OverlayController::dragToCursor() {}

void OverlayController::endDrag() {
  if (!dragging_) return;
  dragging_ = false;
  if (overlay_) {
    keepOnScreen();
    saveSettings();
  }
}

void OverlayController::scheduleSave() {
  if (!settings_ || restoring_ || !overlay_) return;
  save_timer_.start();
}

void OverlayController::saveSettings() {
  if (!settings_ || !overlay_) return;
  settings_->setValue(QStringLiteral("overlay/position"), overlay_->position());
  settings_->setValue(QStringLiteral("overlay/size"), overlay_->size());
  settings_->setValue(QStringLiteral("overlay/opacity"), saved_opacity_);
  const QString disp = displayName();
  if (!disp.isEmpty()) settings_->setValue(QStringLiteral("overlay/displayName"), disp);
  settings_->sync();
}

bool OverlayController::eventFilter(QObject* watched, QEvent* event) {
  if (!event) return false;
  if (watched == overlay_ && (event->type() == QEvent::Hide || event->type() == QEvent::Close)) {
    endDrag();
    setClickThrough(false);
  }
  if (watched == control_ &&
      (event->type() == QEvent::Hide || event->type() == QEvent::Close ||
       (event->type() == QEvent::WindowStateChange &&
        control_->windowState() == Qt::WindowMinimized))) {
    endDrag();
    setClickThrough(false);
  }
  if (watched == control_ && event->type() == QEvent::Close && overlay_) {
    overlay_->hide();
  }
  return QObject::eventFilter(watched, event);
}
} // namespace beatglass::linux_platform
