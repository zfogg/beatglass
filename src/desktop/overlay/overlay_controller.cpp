#include "overlay/overlay_controller.hpp"
#include "overlay/overlay_policy.hpp"
#include <QEvent>
#include <QGuiApplication>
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
    if (updating_screens_) return;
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

void OverlayController::detach() {
  save_timer_.stop();
  drag_timer_.stop();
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
  setCapabilities(beatglass::platform::OverlayCapabilities{});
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
    setCapabilities(beatglass::platform::OverlayCapabilities{});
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

  setCapabilities(native_->probe(overlay_));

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
    auto failed = capabilities_;
    failed.available = false;
    failed.diagnostic = QStringLiteral("Native overlay configuration failed; compact fallback active.");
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
               ? (control_->windowState() == Qt::WindowMinimized ? OverlayControlState::minimized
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
  const QSize size = overlay_->size().isValid()
                         ? overlay_->size().boundedTo(bounds.size())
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
  if (!available() || !capabilities_.positioning_supported ||
      !can_begin_overlay_drag(static_cast<bool>(overlay_), overlay_ && overlay_->isVisible(),
                              click_through_)) {
    return false;
  }
  dragging_ = true;
  if (native_ && native_->beginDrag(overlay_)) {
    drag_timer_.start();
    return true;
  }
  overlay_->startSystemMove();
  return true;
}

void OverlayController::dragToCursor() {
  if (dragging_ && native_ && overlay_) native_->dragToCursor(overlay_);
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
} // namespace beatglass::desktop
