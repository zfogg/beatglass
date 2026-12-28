#pragma once
#include <QIcon>
#include <QObject>
#include <QPointer>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>
#include <functional>
#include <memory>
#include <optional>

class QAction;
class QMenu;
class QWindow;

namespace beatglass::desktop {
class OverlayController;

/**
 * Build the Beatglass application and tray icon from bundled raster PNG fallbacks and SVG artwork.
 * Loads every present ``:/icons/beatglass-{16,24,32,48,64,128}.png`` resource along with
 * ``:/icons/beatglass.svg`` so the icon renders crisply across Linux, Windows, and macOS
 * even when the Qt SVG icon engine plugin is not deployed.
 */
QIcon beatglass_app_icon();

/**
 * GUI-thread-only cross-platform system tray, taskbar notification area, and menu-bar controller.
 * Owns its ``QSettings`` store, context ``QMenu``, ``QAction`` items, and optional ``QSystemTrayIcon``;
 * observes caller-owned main ``QWindow`` and ``OverlayController`` instances via ``QPointer``.
 * Persists the close-to-tray preference under ``tray/close_to_tray`` (default ``false``) and updates
 * ``QGuiApplication::setQuitOnLastWindowClosed`` dynamically so closing the main window hides to tray
 * only when ``closeToTray`` is enabled, a system tray is available, the tray icon is visible, and an
 * explicit quit is not in progress.
 */
class TrayController final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY trayAvailableChanged)
  Q_PROPERTY(bool trayVisible READ trayVisible NOTIFY trayVisibleChanged)
  Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY closeToTrayChanged)

public:
  /** Default Beatglass repository URL opened by the tray context menu. */
  static constexpr const char* kGitHubRepositoryUrl = "https://github.com/zfogg/beatglass";

  /** Injectable test hooks and dependencies for ``TrayController``. */
  struct Options {
    /** Optional ``QSettings`` store; defaults to Beatglass user-scope native settings. */
    std::unique_ptr<QSettings> settings;
    /** Optional deterministic override for ``QSystemTrayIcon::isSystemTrayAvailable()``. */
    std::optional<bool> tray_available_override;
    /** Optional dynamic probe for tray availability (used to test runtime tray loss). */
    std::function<bool()> tray_availability_probe;
    /** Optional unified overlay workflow handler invoked by ``toggleOverlay()`` with desired visibility. */
    std::function<void(bool)> overlay_toggle_handler;
    /** Optional URL opener callback; defaults to ``QDesktopServices::openUrl``. */
    std::function<bool(const QUrl&)> url_opener;
    /** Optional quit callback; defaults to ``QCoreApplication::quit``. */
    std::function<void()> quit_handler;
    /** Optional custom icon; defaults to ``beatglass_app_icon()``. */
    QIcon icon;
  };

  /** Construct on the GUI thread using default settings and platform callbacks. */
  explicit TrayController(QObject* parent = nullptr);

  /** Construct on the GUI thread with explicit settings or test-hook overrides. */
  explicit TrayController(Options options, QObject* parent = nullptr);

  /** Hide and release the tray icon cleanly on destruction. */
  ~TrayController() override;

  /** Attach the caller-owned main window and optional ``OverlayController``. */
  void attach(QWindow* mainWindow, OverlayController* overlayController);

  /** Show the system tray icon when a system tray is available. Returns true while visible. */
  bool showTrayIcon();

  /** Hide the system tray icon cleanly if currently visible. */
  void hideTrayIcon();

  /** Return true when the host desktop session provides a system tray (or test override is true). */
  bool trayAvailable() const noexcept;

  /** Return true while the Beatglass tray icon is currently shown. */
  bool trayVisible() const noexcept { return tray_visible_; }

  /** Return the persisted preference controlling whether closing the main window hides to tray. */
  bool closeToTray() const noexcept { return close_to_tray_; }

  /** Update and immediately persist the close-to-tray preference under ``tray/close_to_tray``. */
  void setCloseToTray(bool enabled);

  /** Return true when closing the main window should hide to tray rather than quitting Beatglass. */
  Q_INVOKABLE bool shouldHideOnClose() const noexcept;

  /** Hide the main window while keeping Beatglass running in the system tray. */
  Q_INVOKABLE void hideMainWindowToTray();

  /** Restore, show, raise, and activate the main Beatglass window. */
  Q_INVOKABLE void openMainWindow();

  /** Re-probe system tray availability and restore a hidden main window if the tray was lost. */
  Q_INVOKABLE void refreshTrayAvailability();

  /** Toggle the floating DJ overlay via the unified UI/tray workflow when connected. */
  Q_INVOKABLE void toggleOverlay();

  /** Open the Beatglass GitHub repository in the user's default web browser. */
  Q_INVOKABLE void openGitHubRepository();

  /** Mark quitting in progress, hide the overlay and tray icon cleanly, and quit the application. */
  Q_INVOKABLE void requestQuit();

  /** Handle a ``QSystemTrayIcon`` activation reason; left-click and double-click open the main window. */
  void handleActivation(QSystemTrayIcon::ActivationReason reason);

  /** Return the owned tray context menu for inspection or testing. */
  QMenu* contextMenu() const noexcept { return menu_.get(); }

  /** Return the "Open Beatglass" menu action. */
  QAction* openAction() const noexcept { return open_action_; }

  /** Return the dynamic "Show Overlay" / "Hide Overlay" menu action. */
  QAction* toggleOverlayAction() const noexcept { return toggle_overlay_action_; }

  /** Return the "Open GitHub Repository" menu action. */
  QAction* githubAction() const noexcept { return github_action_; }

  /** Return the "Quit Beatglass" menu action. */
  QAction* quitAction() const noexcept { return quit_action_; }

signals:
  /** Emitted when system tray availability changes. */
  void trayAvailableChanged();

  /** Emitted when the tray icon transitions between shown and hidden states. */
  void trayVisibleChanged();

  /** Emitted after the persisted ``closeToTray`` preference changes. */
  void closeToTrayChanged();

  /** Emitted when the tray requests showing the floating DJ overlay through the unified UI state machine. */
  void overlayShowRequested();

  /** Emitted when the tray requests hiding the floating DJ overlay through the unified UI state machine. */
  void overlayHideRequested();

  /** Emitted when system tray loss restores a hidden main window so Beatglass never strands the user. */
  void trayLostRestoredMainWindow();

private:
  void syncOverlayAction();
  void syncQuitOnLastWindowClosed();
  void restoreMainWindowIfStranded();

  std::unique_ptr<QSettings> settings_;
  std::optional<bool> tray_available_override_;
  std::function<bool()> tray_availability_probe_;
  std::function<void(bool)> overlay_toggle_handler_;
  std::function<bool(const QUrl&)> url_opener_;
  std::function<void()> quit_handler_;
  QIcon icon_;

  QPointer<QWindow> main_window_;
  QPointer<OverlayController> overlay_;

  // Declared before tray_icon_ so tray_icon_ is destroyed before its menu.
  std::unique_ptr<QMenu> menu_;
  std::unique_ptr<QSystemTrayIcon> tray_icon_;
  QTimer availability_timer_;
  QAction* open_action_{nullptr};
  QAction* toggle_overlay_action_{nullptr};
  QAction* github_action_{nullptr};
  QAction* quit_action_{nullptr};

  bool close_to_tray_{false};
  bool tray_visible_{false};
  bool last_tray_available_{false};
  bool hidden_to_tray_{false};
  bool quitting_{false};
};
} // namespace beatglass::desktop
