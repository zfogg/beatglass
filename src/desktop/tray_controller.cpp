#include "tray_controller.hpp"
#include "overlay/overlay_controller.hpp"
#include <QAction>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFile>
#include <QGuiApplication>
#include <QMenu>
#include <QSize>
#include <QWindow>
#include <utility>

namespace beatglass::desktop {
namespace {
constexpr const char* kCloseToTrayKey = "tray/close_to_tray";
} // namespace

QIcon beatglass_app_icon() {
  QIcon icon;
  static constexpr int kIconSizes[] = {16, 24, 32, 48, 64, 128};
  for (const int size : kIconSizes) {
    const QString path = QStringLiteral(":/icons/beatglass-%1.png").arg(size);
    if (QFile::exists(path)) {
      icon.addFile(path, QSize(size, size));
    }
  }
  const QString svg_path = QStringLiteral(":/icons/beatglass.svg");
  if (QFile::exists(svg_path)) {
    icon.addFile(svg_path);
  }
  return icon;
}

TrayController::TrayController(QObject* parent) : TrayController(Options{}, parent) {}

TrayController::TrayController(Options options, QObject* parent)
    : QObject(parent),
      settings_(std::move(options.settings)),
      tray_available_override_(options.tray_available_override),
      url_opener_(std::move(options.url_opener)),
      quit_handler_(std::move(options.quit_handler)),
      icon_(std::move(options.icon)),
      menu_(std::make_unique<QMenu>()) {
  if (!settings_) {
    settings_ = std::make_unique<QSettings>(QSettings::NativeFormat, QSettings::UserScope,
                                            QStringLiteral("Beatglass"), QStringLiteral("Beatglass"));
  }
  if (!url_opener_) {
    url_opener_ = [](const QUrl& url) { return QDesktopServices::openUrl(url); };
  }
  if (!quit_handler_) {
    quit_handler_ = [] { QCoreApplication::quit(); };
  }
  if (icon_.isNull()) {
    icon_ = beatglass_app_icon();
  }

  close_to_tray_ = settings_->value(QString::fromLatin1(kCloseToTrayKey), false).toBool();

  open_action_ = menu_->addAction(QStringLiteral("Open Beatglass"));
  open_action_->setToolTip(QStringLiteral("Show and focus the main Beatglass window"));
  connect(open_action_, &QAction::triggered, this, &TrayController::openMainWindow);

  toggle_overlay_action_ = menu_->addAction(QStringLiteral("Show Overlay"));
  connect(toggle_overlay_action_, &QAction::triggered, this, &TrayController::toggleOverlay);

  menu_->addSeparator();

  github_action_ = menu_->addAction(QStringLiteral("Open GitHub Repository"));
  github_action_->setToolTip(QStringLiteral("Open Beatglass on GitHub in your browser"));
  connect(github_action_, &QAction::triggered, this, &TrayController::openGitHubRepository);

  menu_->addSeparator();

  quit_action_ = menu_->addAction(QStringLiteral("Quit Beatglass"));
  quit_action_->setToolTip(QStringLiteral("Exit Beatglass cleanly"));
  connect(quit_action_, &QAction::triggered, this, &TrayController::requestQuit);

  syncOverlayAction();
  syncQuitOnLastWindowClosed();
}

TrayController::~TrayController() {
  hideTrayIcon();
  if (tray_icon_) {
    tray_icon_->setContextMenu(nullptr);
    tray_icon_.reset();
  }
}

void TrayController::attach(QWindow* mainWindow, OverlayController* overlayController) {
  if (overlay_) {
    disconnect(overlay_, nullptr, this, nullptr);
  }
  main_window_ = mainWindow;
  overlay_ = overlayController;

  if (overlay_) {
    connect(overlay_, &OverlayController::availableChanged, this, &TrayController::syncOverlayAction);
    connect(overlay_, &OverlayController::visibleChanged, this, &TrayController::syncOverlayAction);
    connect(overlay_, &QObject::destroyed, this, [this] {
      overlay_ = nullptr;
      syncOverlayAction();
    });
  }
  syncOverlayAction();
}

bool TrayController::trayAvailable() const noexcept {
  if (tray_available_override_.has_value()) {
    return *tray_available_override_;
  }
  return QSystemTrayIcon::isSystemTrayAvailable();
}

bool TrayController::showTrayIcon() {
  if (quitting_ || !trayAvailable()) {
    hideTrayIcon();
    return false;
  }

  if (QSystemTrayIcon::isSystemTrayAvailable()) {
    if (!tray_icon_) {
      tray_icon_ = std::make_unique<QSystemTrayIcon>(icon_);
      tray_icon_->setToolTip(QStringLiteral("Beatglass"));
      tray_icon_->setContextMenu(menu_.get());
      connect(tray_icon_.get(), &QSystemTrayIcon::activated, this, &TrayController::handleActivation);
    } else {
      tray_icon_->setIcon(icon_);
      tray_icon_->setToolTip(QStringLiteral("Beatglass"));
      tray_icon_->setContextMenu(menu_.get());
    }
    tray_icon_->show();
  }

  const bool now_visible = tray_available_override_.has_value()
                               ? *tray_available_override_
                               : (tray_icon_ && tray_icon_->isVisible());
  if (tray_visible_ != now_visible) {
    tray_visible_ = now_visible;
    syncQuitOnLastWindowClosed();
    emit trayVisibleChanged();
  } else {
    syncQuitOnLastWindowClosed();
  }
  return tray_visible_;
}

void TrayController::hideTrayIcon() {
  if (tray_icon_) {
    tray_icon_->hide();
  }
  if (tray_visible_) {
    tray_visible_ = false;
    syncQuitOnLastWindowClosed();
    emit trayVisibleChanged();
  } else {
    syncQuitOnLastWindowClosed();
  }
}

void TrayController::setCloseToTray(bool enabled) {
  if (close_to_tray_ == enabled) return;
  close_to_tray_ = enabled;
  if (settings_) {
    settings_->setValue(QString::fromLatin1(kCloseToTrayKey), close_to_tray_);
    settings_->sync();
  }
  syncQuitOnLastWindowClosed();
  emit closeToTrayChanged();
}

bool TrayController::shouldHideOnClose() const noexcept {
  return !quitting_ && close_to_tray_ && trayAvailable() && tray_visible_;
}

void TrayController::hideMainWindowToTray() {
  syncQuitOnLastWindowClosed();
  if (main_window_) {
    main_window_->hide();
  }
}

void TrayController::openMainWindow() {
  if (!main_window_) return;
  if (main_window_->windowStates().testFlag(Qt::WindowMinimized)) {
    main_window_->showNormal();
  } else {
    main_window_->show();
  }
  main_window_->raise();
  main_window_->requestActivate();
}

void TrayController::toggleOverlay() {
  if (!overlay_ || !overlay_->available()) return;
  if (overlay_->visible()) {
    overlay_->hideOverlay();
  } else {
    if (main_window_ && (!main_window_->isVisible() ||
                         main_window_->windowStates().testFlag(Qt::WindowMinimized))) {
      openMainWindow();
    }
    overlay_->showOverlay();
  }
  syncOverlayAction();
}

void TrayController::openGitHubRepository() {
  if (url_opener_) {
    url_opener_(QUrl(QString::fromLatin1(kGitHubRepositoryUrl)));
  }
}

void TrayController::requestQuit() {
  quitting_ = true;
  syncQuitOnLastWindowClosed();
  if (overlay_) {
    overlay_->hideOverlay();
  }
  hideTrayIcon();
  if (quit_handler_) {
    quit_handler_();
  }
}

void TrayController::handleActivation(QSystemTrayIcon::ActivationReason reason) {
  if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
    openMainWindow();
  }
}

void TrayController::syncOverlayAction() {
  if (!toggle_overlay_action_) return;
  if (!overlay_ || !overlay_->available()) {
    toggle_overlay_action_->setEnabled(false);
    toggle_overlay_action_->setText(QStringLiteral("Show Overlay (Unavailable)"));
    const QString diagnostic = overlay_ ? overlay_->diagnostic().trimmed() : QString{};
    toggle_overlay_action_->setToolTip(
        diagnostic.isEmpty()
            ? QStringLiteral("Floating DJ overlay is unavailable on this display session.")
            : diagnostic);
    return;
  }

  toggle_overlay_action_->setEnabled(true);
  if (overlay_->visible()) {
    toggle_overlay_action_->setText(QStringLiteral("Hide Overlay"));
    toggle_overlay_action_->setToolTip(QStringLiteral("Hide the floating Beatglass DJ overlay"));
  } else {
    toggle_overlay_action_->setText(QStringLiteral("Show Overlay"));
    toggle_overlay_action_->setToolTip(QStringLiteral("Show the floating Beatglass DJ overlay"));
  }
}

void TrayController::syncQuitOnLastWindowClosed() {
  if (qGuiApp) {
    QGuiApplication::setQuitOnLastWindowClosed(!shouldHideOnClose());
  }
}
} // namespace beatglass::desktop
