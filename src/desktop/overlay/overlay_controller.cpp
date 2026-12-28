#include "overlay/overlay_controller.hpp"
#include "overlay/overlay_policy.hpp"
#include <QEvent>
#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QQuickWindow>
#include <QScreen>
#include <algorithm>
#include <cmath>
#include <utility>

namespace beatglass::desktop {
OverlayController::OverlayController(std::unique_ptr<beatglass::platform::OverlayNative> native,
                                     QObject* parent,
                                     std::unique_ptr<QSettings> settings)
    : QObject(parent),
      native_(native ? std::move(native) : beatglass::platform::make_overlay_native()),
      settings_(std::move(settings)) {
  save_timer_.setSingleShot(true);
  save_timer_.setInterval(150);
  connect(&save_timer_, &QTimer::timeout, this, &OverlayController::saveSettings);

  screen_timer_.setSingleShot(true);
  screen_timer_.setInterval(0);
  connect(&screen_timer_, &QTimer::timeout, this, [this] {
    if (updating_screens_ || attaching_) return;
    updating_screens_ = true;
    if (overlay_ && available()) keepOnScreen();
    emit screensChanged();
    emit screenNamesChanged();
    updating_screens_ = false;
  });

  drag_timer_.setInterval(16);
  connect(&drag_timer_, &QTimer::timeout, this, &OverlayController::dragToCursor);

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

OverlayController::~OverlayController() { detach(); }

void OverlayController::observeScreen(QScreen* screen) {
  if (!screen) return;
  connect(screen, &QScreen::geometryChanged, this, &OverlayController::scheduleScreenUpdate, Qt::UniqueConnection);
  connect(screen, &QScreen::availableGeometryChanged, this, &OverlayController::scheduleScreenUpdate, Qt::UniqueConnection);
}

void OverlayController::scheduleScreenUpdate() {
  if (attaching_ || updating_screens_) return;
  if (!screen_timer_.isActive()) screen_timer_.start();
}

void OverlayController::setCapabilities(beatglass::platform::OverlayCapabilities next) {
  const bool changed = capabilities_.backend != next.backend ||
                       capabilities_.available != next.available ||
                       capabilities_.click_through_supported != next.click_through_supported ||
                       capabilities_.positioning_supported != next.positioning_supported ||
                       capabilities_.backend_name != next.backend_name ||
                       capabilities_.diagnostic != next.diagnostic;
  capabilities_ = std::move(next);
  if (changed) emit availableChanged();
}

QScreen* OverlayController::resolveScreen() const {
  if (!overlay_) return QGuiApplication::primaryScreen();
  auto* screen = QGuiApplication::screenAt(overlay_->geometry().center());
  if (!screen) screen = overlay_->screen();
  if (!screen) screen = QGuiApplication::primaryScreen();
  return screen;
}

void OverlayController::detach() {
  const bool had_pending_save = save_timer_.isActive();
  save_timer_.stop();
  if (had_pending_save) saveSettings();
  screen_timer_.stop();
  if (dragging_) {
    dragging_ = false;
    drag_timer_.stop();
    if (native_) native_->endDrag();
  } else {
    drag_timer_.stop();
  }
  const bool was_available = available();
  const bool was_click_through = click_through_;
  const bool was_visible = overlay_visible_;
  const beatglass::platform::OverlayCapabilities empty_caps{};
  const bool caps_changed = capabilities_.backend != empty_caps.backend ||
                            capabilities_.available != empty_caps.available ||
                            capabilities_.click_through_supported != empty_caps.click_through_supported ||
                            capabilities_.positioning_supported != empty_caps.positioning_supported ||
                            capabilities_.backend_name != empty_caps.backend_name ||
                            capabilities_.diagnostic != empty_caps.diagnostic;
  click_through_ = false;
  if (overlay_) {
    if (native_ && capabilities_.available) {
      applying_native_ = true;
      native_->apply(overlay_, false, resolveScreen(), overlay_->geometry());
      applying_native_ = false;
    }
    overlay_->hide();
    overlay_->removeEventFilter(this);
    disconnect(overlay_, nullptr, this, nullptr);
  }
  if (control_) {
    control_->removeEventFilter(this);
    disconnect(control_, nullptr, this, nullptr);
  }
  overlay_ = nullptr;
  control_ = nullptr;
  overlay_visible_ = false;
  if (native_) native_->reset();
  capabilities_ = empty_caps;
  if (was_click_through) emit clickThroughChanged();
  if (was_visible) emit visibleChanged();
  if (was_available || caps_changed) emit availableChanged();
}

bool OverlayController::attach(QQuickWindow* overlay, QWindow* control) {
  detach();
  if (!overlay || !control || overlay == control || !native_) return false;
  attaching_ = true;
  overlay_ = overlay;
  control_ = control;

  connect(overlay_, &QObject::destroyed, this, [this] {
    save_timer_.stop();
    drag_timer_.stop();
    dragging_ = false;
    // QPointer<QQuickWindow> overlay_ is already cleared before QObject::destroyed runs.
    const bool was_available = capabilities_.available && static_cast<bool>(control_);
    const bool was_click_through = click_through_;
    const bool was_visible = overlay_visible_;
    overlay_ = nullptr;
    overlay_visible_ = false;
    click_through_ = false;
    if (native_) native_->reset();
    capabilities_ = beatglass::platform::OverlayCapabilities{};
    if (was_click_through) emit clickThroughChanged();
    if (was_visible) emit visibleChanged();
    if (was_available) emit availableChanged();
  });
  connect(control_, &QObject::destroyed, this, [this] {
    const bool had_pending_save = save_timer_.isActive();
    save_timer_.stop();
    if (had_pending_save) saveSettings();
    endDrag();
    // QPointer<QWindow> control_ is already cleared before QObject::destroyed runs.
    const bool was_available = capabilities_.available && static_cast<bool>(overlay_);
    const bool was_click_through = click_through_;
    click_through_ = false;
    if (overlay_) {
      if (native_ && capabilities_.available) {
        applying_native_ = true;
        native_->apply(overlay_, false, resolveScreen(), overlay_->geometry());
        applying_native_ = false;
      }
      overlay_->hide();
    }
    control_ = nullptr;
    if (was_click_through) emit clickThroughChanged();
    if (was_available) emit availableChanged();
  });

  overlay_->installEventFilter(this);
  control_->installEventFilter(this);

  connect(overlay_, &QWindow::xChanged, this, [this] {
    if (attaching_) return;
    emit geometryChanged();
    scheduleSave();
  });
  connect(overlay_, &QWindow::yChanged, this, [this] {
    if (attaching_) return;
    emit geometryChanged();
    scheduleSave();
  });
  connect(overlay_, &QWindow::widthChanged, this, [this] {
    if (attaching_) return;
    emit geometryChanged();
    scheduleSave();
  });
  connect(overlay_, &QWindow::heightChanged, this, [this] {
    if (attaching_) return;
    emit geometryChanged();
    scheduleSave();
  });
  connect(overlay_, &QWindow::screenChanged, this, [this](QScreen*) {
    if (attaching_ || updating_screens_) return;
    emit geometryChanged();
    scheduleSave();
  });
  connect(overlay_, &QWindow::visibleChanged, this, [this](bool shown) {
    if (attaching_) return;
    if (overlay_visible_ == shown) return;
    overlay_visible_ = shown;
    emit visibleChanged();
  });

  capabilities_ = native_->probe(overlay_);

  bool restored_opacity = false;
  if (settings_) {
    restoring_ = true;
    const auto saved_pos = settings_->value(QStringLiteral("overlay/position"));
    const auto saved_size = settings_->value(QStringLiteral("overlay/size"));
    bool restored_geometry = false;
    if (saved_pos.canConvert<QPoint>()) {
      overlay_->setPosition(saved_pos.toPoint());
      restored_geometry = true;
    }
    if (saved_size.canConvert<QSize>()) {
      const QSize size = saved_size.toSize();
      if (size.width() > 0 && size.height() > 0) {
        overlay_->resize(size);
        restored_geometry = true;
      }
    }
    if (!restored_geometry) {
      const QRect legacy_geometry = settings_->value(QStringLiteral("overlay/geometry")).toRect();
      if (legacy_geometry.isValid() && legacy_geometry.width() > 0 &&
          legacy_geometry.height() > 0 && legacy_geometry.width() <= 10000 &&
          legacy_geometry.height() <= 10000) {
        overlay_->setGeometry(legacy_geometry);
      }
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
      restored_opacity = true;
    }
    restoring_ = false;
    have_snapshot_ = true;
    saved_geometry_ = overlay_->geometry();
  }

  clampToScreen();

  if (capabilities_.available && !applyNative()) {
    capabilities_.available = false;
    capabilities_.diagnostic = QStringLiteral("Native overlay configuration failed; compact fallback active.");
  }

  screen_timer_.stop();
  attaching_ = false;
  const bool now_visible = overlay_ && overlay_->isVisible();
  const bool visibility_changed = overlay_visible_ != now_visible;
  overlay_visible_ = now_visible;

  emit availableChanged();
  if (visibility_changed) emit visibleChanged();
  if (restored_opacity) emit opacityChanged();
  emit geometryChanged();
  emit screenNamesChanged();

  return available();
}

bool OverlayController::applyNative() {
  if (!overlay_ || !native_ || !capabilities_.available) return false;
  applying_native_ = true;
  const bool ok = native_->apply(overlay_, click_through_, resolveScreen(), overlay_->geometry());
  applying_native_ = false;
  return ok;
}

bool OverlayController::showOverlay() {
  if (!available() || !overlay_ || !control_ || !control_->isVisible() ||
      control_->windowStates().testFlag(Qt::WindowMinimized)) {
    return false;
  }
  clampToScreen();
  if (!applyNative()) return false;
  overlay_->show();
  if (capabilities_.backend == beatglass::platform::OverlayBackendKind::macos_appkit &&
      !applyNative()) {
    overlay_->hide();
    auto failed = capabilities_;
    failed.available = false;
    failed.diagnostic = QStringLiteral("Native overlay post-show configuration failed; compact fallback active.");
    setCapabilities(failed);
    if (click_through_) {
      click_through_ = false;
      emit clickThroughChanged();
    }
    return false;
  }
  return true;
}

bool OverlayController::hideOverlay() {
  setClickThrough(false);
  endDrag();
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

qreal OverlayController::opacity() const { return overlay_ ? overlay_->opacity() : saved_opacity_; }

QRect OverlayController::geometry() const { return overlay_ ? overlay_->geometry() : QRect{}; }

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
    const auto control_state = !control_
        ? OverlayControlState::unavailable
        : (control_->isVisible()
               ? (control_->windowStates().testFlag(Qt::WindowMinimized)
                      ? OverlayControlState::minimized
                      : OverlayControlState::visible)
               : OverlayControlState::hidden);
    if (!can_enable_click_through(
            static_cast<bool>(overlay_), overlay_ && control_ && overlay_.data() == control_.data(),
            control_state)) {
      return false;
    }
  }
  const bool previous = click_through_;
  if (enabled) endDrag();
  click_through_ = enabled;
  if (overlay_ && native_ && capabilities_.available && !applyNative()) {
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

bool OverlayController::visible() const {
  return overlay_ && overlay_->isVisible();
}

void OverlayController::clampToScreen() {
  if (!overlay_) return;
  auto* screen = resolveScreen();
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
  if (overlay_->geometry() != rect) overlay_->setGeometry(rect);
  saved_geometry_ = rect;
  have_snapshot_ = true;
  scheduleSave();
}

void OverlayController::keepOnScreen() {
  clampToScreen();
  if (available() && overlay_ && overlay_->isVisible() && !attaching_) applyNative();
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
  const QSize size = overlay_->size().isValid()
                         ? overlay_->size().boundedTo(bounds.size())
                         : QSize(std::min(320, bounds.width()), std::min(140, bounds.height()));
  const bool prev_updating = updating_screens_;
  updating_screens_ = true;
  overlay_->setScreen(screen);
  overlay_->setGeometry(QRect(bounds.center() - QPoint(size.width() / 2, size.height() / 2), size));
  clampToScreen();
  if (available()) applyNative();
  updating_screens_ = prev_updating;
  emit geometryChanged();
  return true;
}

bool OverlayController::resizeOverlay(int width, int height) {
  if (!overlay_ || width <= 0 || height <= 0) return false;
  overlay_->resize(width, height);
  clampToScreen();
  if (available()) applyNative();
  emit geometryChanged();
  return true;
}

bool OverlayController::beginDrag() {
  if (!available() || !capabilities_.positioning_supported ||
      !can_begin_overlay_drag(static_cast<bool>(overlay_), overlay_ && overlay_->isVisible(),
                              click_through_)) {
    return false;
  }
  if (native_ && native_->beginDrag(overlay_)) {
    dragging_ = true;
    drag_timer_.start();
    return true;
  }
  dragging_ = false;
  overlay_->startSystemMove();
  return true;
}

void OverlayController::dragToCursor() {
  if (!dragging_) return;
  if (!native_ || !overlay_ || !native_->dragToCursor(overlay_)) {
    endDrag();
  }
}

void OverlayController::endDrag() {
  if (!dragging_) return;
  dragging_ = false;
  drag_timer_.stop();
  if (native_) native_->endDrag();
  if (overlay_) {
    keepOnScreen();
    saveSettings();
  }
}

void OverlayController::scheduleSave() {
  if (!settings_ || restoring_ || attaching_ || !overlay_) return;
  save_timer_.start();
}

void OverlayController::saveSettings() {
  if (!settings_ || !overlay_) return;
  settings_->setValue(QStringLiteral("overlay/position"), overlay_->position());
  settings_->setValue(QStringLiteral("overlay/size"), overlay_->size());
  settings_->setValue(QStringLiteral("overlay/geometry"), overlay_->geometry());
  settings_->setValue(QStringLiteral("overlay/opacity"), saved_opacity_);
  const QString disp = displayName();
  if (!disp.isEmpty()) settings_->setValue(QStringLiteral("overlay/displayName"), disp);
  settings_->sync();
}

bool OverlayController::eventFilter(QObject* watched, QEvent* event) {
  if (!event) return false;
  if (watched == overlay_) {
    if (!applying_native_ && (event->type() == QEvent::Hide || event->type() == QEvent::Close)) {
      endDrag();
      setClickThrough(false);
    } else if (event->type() == QEvent::PlatformSurface &&
               static_cast<QPlatformSurfaceEvent*>(event)->surfaceEventType() ==
                   QPlatformSurfaceEvent::SurfaceCreated) {
      const QPointer<QQuickWindow> expected = overlay_;
      QTimer::singleShot(0, this, [this, expected] {
        if (expected && expected == overlay_ && available() && !applying_native_ && !applyNative()) {
          expected->hide();
          auto failed = capabilities_;
          failed.available = false;
          failed.diagnostic = QStringLiteral("Native overlay surface reconfiguration failed; compact fallback active.");
          setCapabilities(failed);
          if (click_through_) {
            click_through_ = false;
            emit clickThroughChanged();
          }
        }
      });
    }
  }
  if (watched == control_) {
    const bool minimized = event->type() == QEvent::WindowStateChange &&
                           control_->windowStates().testFlag(Qt::WindowMinimized);
    // On Wayland xdg-shell, xdg_toplevel.set_minimized does not set Qt::WindowMinimized or
    // emit QEvent::Hide; instead the compositor stops exposing the control surface.
    const bool unexposed = event->type() == QEvent::Expose && !control_->isExposed();
    if (event->type() == QEvent::Hide || event->type() == QEvent::Close || minimized || unexposed) {
      endDrag();
      setClickThrough(false);
    }
    if (event->type() == QEvent::Close && overlay_) {
      overlay_->hide();
    }
  }
  return QObject::eventFilter(watched, event);
}
} // namespace beatglass::desktop
