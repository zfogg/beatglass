#include "overlay/overlay_controller.hpp"
#include "tray_controller.hpp"
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest/QtTest>
#include <memory>

namespace {
class FakeOverlayNative final : public beatglass::platform::OverlayNative {
public:
  explicit FakeOverlayNative(bool available) {
    caps_.backend = available ? beatglass::platform::OverlayBackendKind::linux_x11
                              : beatglass::platform::OverlayBackendKind::unavailable;
    caps_.available = available;
    caps_.click_through_supported = available;
    caps_.positioning_supported = available;
    caps_.backend_name = available ? QStringLiteral("TestNative") : QStringLiteral("Unavailable");
    caps_.diagnostic = available ? QString{} : QStringLiteral("Overlay unavailable in test session");
  }

  beatglass::platform::OverlayCapabilities probe(QQuickWindow*) override { return caps_; }
  bool apply(QQuickWindow*, bool, QScreen*, const QRect&) override { return caps_.available; }
  bool beginDrag(QQuickWindow*) override { return false; }
  bool dragToCursor(QQuickWindow*) override { return false; }
  void endDrag() override {}
  void reset() noexcept override {}

  beatglass::platform::OverlayCapabilities caps_;
};
} // namespace

class TrayControllerTest final : public QObject {
  Q_OBJECT

private slots:
  void bundledAppIconProvidesRasterPixmaps() {
    const QIcon icon = beatglass::desktop::beatglass_app_icon();
    QVERIFY(!icon.isNull());
    QVERIFY(!icon.pixmap(16, 16).isNull());
    QVERIFY(!icon.pixmap(32, 32).isNull());
    QVERIFY(!icon.pixmap(64, 64).isNull());
    QVERIFY(!icon.pixmap(128, 128).isNull());
  }

  void closeToTrayPersistsInQSettingsWithDefaultFalse() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ini = dir.filePath(QStringLiteral("tray.ini"));

    {
      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(ini, QSettings::IniFormat);
      opts.tray_available_override = true;
      beatglass::desktop::TrayController controller(std::move(opts));
      QSignalSpy spy(&controller, &beatglass::desktop::TrayController::closeToTrayChanged);

      QVERIFY(!controller.closeToTray());
      controller.setCloseToTray(false);
      QCOMPARE(spy.count(), 0);

      controller.setCloseToTray(true);
      QVERIFY(controller.closeToTray());
      QCOMPARE(spy.count(), 1);
    }

    {
      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(ini, QSettings::IniFormat);
      opts.tray_available_override = true;
      beatglass::desktop::TrayController reloaded(std::move(opts));
      QVERIFY(reloaded.closeToTray());

      reloaded.setCloseToTray(false);
      QVERIFY(!reloaded.closeToTray());
    }

    {
      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(ini, QSettings::IniFormat);
      opts.tray_available_override = true;
      beatglass::desktop::TrayController reloaded_again(std::move(opts));
      QVERIFY(!reloaded_again.closeToTray());
    }
  }

  void shouldHideOnCloseMatrixAndQuitOnLastWindowClosedSync() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // Tray unavailable -> never hides on close even when closeToTray is true.
    {
      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("unavail.ini")),
                                                  QSettings::IniFormat);
      opts.tray_available_override = false;
      beatglass::desktop::TrayController controller(std::move(opts));
      QVERIFY(!controller.trayAvailable());
      QVERIFY(!controller.showTrayIcon());
      QVERIFY(!controller.trayVisible());
      controller.setCloseToTray(true);
      QVERIFY(!controller.shouldHideOnClose());
      QVERIFY(QGuiApplication::quitOnLastWindowClosed());
    }

    // Tray available -> depends on trayVisible, closeToTray, and quitting state.
    {
      int quit_count = 0;
      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("avail.ini")),
                                                  QSettings::IniFormat);
      opts.tray_available_override = true;
      opts.quit_handler = [&quit_count] { ++quit_count; };
      beatglass::desktop::TrayController controller(std::move(opts));

      QVERIFY(controller.trayAvailable());
      QVERIFY(!controller.trayVisible());
      QVERIFY(!controller.shouldHideOnClose());
      QVERIFY(QGuiApplication::quitOnLastWindowClosed());

      // Visible tray, closeToTray == false -> still quits on close.
      QVERIFY(controller.showTrayIcon());
      QVERIFY(controller.trayVisible());
      QVERIFY(!controller.shouldHideOnClose());
      QVERIFY(QGuiApplication::quitOnLastWindowClosed());

      // Visible tray, closeToTray == true -> hides on close.
      controller.setCloseToTray(true);
      QVERIFY(controller.shouldHideOnClose());
      QVERIFY(!QGuiApplication::quitOnLastWindowClosed());

      // Hiding tray icon disables close-to-tray immediately.
      controller.hideTrayIcon();
      QVERIFY(!controller.trayVisible());
      QVERIFY(!controller.shouldHideOnClose());
      QVERIFY(QGuiApplication::quitOnLastWindowClosed());

      // Re-showing tray icon re-enables close-to-tray.
      QVERIFY(controller.showTrayIcon());
      QVERIFY(controller.shouldHideOnClose());
      QVERIFY(!QGuiApplication::quitOnLastWindowClosed());

      // Requesting quit disables shouldHideOnClose, hides tray, restores quitOnLastWindowClosed.
      controller.requestQuit();
      QCOMPARE(quit_count, 1);
      QVERIFY(!controller.trayVisible());
      QVERIFY(!controller.shouldHideOnClose());
      QVERIFY(QGuiApplication::quitOnLastWindowClosed());
    }
  }

  void openBeatglassActionAndActivationRestoreHiddenAndMinimizedWindow() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    beatglass::desktop::TrayController::Options opts;
    opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("open.ini")),
                                                QSettings::IniFormat);
    opts.tray_available_override = true;
    beatglass::desktop::TrayController controller(std::move(opts));

    QQuickWindow main_window;
    main_window.resize(640, 480);
    main_window.show();
    controller.attach(&main_window, nullptr);
    QVERIFY(controller.showTrayIcon());
    controller.setCloseToTray(true);

    // Hide to tray and restore via "Open Beatglass" context menu action.
    controller.hideMainWindowToTray();
    QVERIFY(!main_window.isVisible());
    QVERIFY(controller.openAction() != nullptr);
    QCOMPARE(controller.openAction()->text(), QStringLiteral("Open Beatglass"));
    controller.openAction()->trigger();
    QVERIFY(main_window.isVisible());

    // Minimize and restore via left-click (Trigger).
    main_window.setWindowStates(Qt::WindowMinimized);
    QVERIFY(main_window.windowStates().testFlag(Qt::WindowMinimized));
    controller.handleActivation(QSystemTrayIcon::Trigger);
    QVERIFY(main_window.isVisible());
    QVERIFY(!main_window.windowStates().testFlag(Qt::WindowMinimized));

    // Hide again and verify Context activation does not force-open, while DoubleClick does.
    controller.hideMainWindowToTray();
    QVERIFY(!main_window.isVisible());
    controller.handleActivation(QSystemTrayIcon::Context);
    QVERIFY(!main_window.isVisible());
    controller.handleActivation(QSystemTrayIcon::DoubleClick);
    QVERIFY(main_window.isVisible());
  }

  void toggleOverlayActionSyncsWithOverlayAvailabilityAndVisibility() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // Unavailable overlay -> action disabled with clear label and diagnostic tooltip.
    {
      beatglass::desktop::OverlayController unavailable_overlay(
          std::make_unique<FakeOverlayNative>(false));
      QQuickWindow control;
      QQuickWindow overlay_win;
      control.resize(640, 480);
      overlay_win.resize(320, 140);
      control.show();
      QVERIFY(!unavailable_overlay.attach(&overlay_win, &control));

      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("ov-unavail.ini")),
                                                  QSettings::IniFormat);
      opts.tray_available_override = true;
      beatglass::desktop::TrayController controller(std::move(opts));
      controller.attach(&control, &unavailable_overlay);

      QVERIFY(controller.toggleOverlayAction() != nullptr);
      QVERIFY(!controller.toggleOverlayAction()->isEnabled());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Show Overlay (Unavailable)"));
      QVERIFY(!controller.toggleOverlayAction()->toolTip().isEmpty());
    }

    // Available overlay -> dynamically syncs Show Overlay <-> Hide Overlay.
    {
      beatglass::desktop::OverlayController overlay(std::make_unique<FakeOverlayNative>(true));
      QQuickWindow control;
      QQuickWindow overlay_win;
      control.resize(640, 480);
      overlay_win.resize(320, 140);
      control.show();
      QVERIFY(overlay.attach(&overlay_win, &control));

      beatglass::desktop::TrayController::Options opts;
      opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("ov-avail.ini")),
                                                  QSettings::IniFormat);
      opts.tray_available_override = true;
      beatglass::desktop::TrayController controller(std::move(opts));
      controller.attach(&control, &overlay);

      QVERIFY(controller.toggleOverlayAction()->isEnabled());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Show Overlay"));

      QSignalSpy visible_spy(&overlay, &beatglass::desktop::OverlayController::visibleChanged);
      controller.toggleOverlayAction()->trigger();
      QVERIFY(overlay.visible());
      QVERIFY(overlay_win.isVisible());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Hide Overlay"));
      QVERIFY(visible_spy.count() >= 1);

      controller.toggleOverlayAction()->trigger();
      QVERIFY(!overlay.visible());
      QVERIFY(!overlay_win.isVisible());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Show Overlay"));

      // External show/hide on OverlayController also updates the tray menu text.
      QVERIFY(overlay.showOverlay());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Hide Overlay"));
      QVERIFY(overlay.hideOverlay());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Show Overlay"));

      // Showing overlay while main window is hidden to tray restores main window first so it succeeds.
      control.hide();
      QVERIFY(!control.isVisible());
      controller.toggleOverlayAction()->trigger();
      QVERIFY(control.isVisible());
      QVERIFY(overlay.visible());
      QCOMPARE(controller.toggleOverlayAction()->text(), QStringLiteral("Hide Overlay"));
    }
  }

  void githubAndQuitMenuActionsInvokeCallbacksAndCleanUp() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QUrl opened_url;
    int quit_calls = 0;

    beatglass::desktop::OverlayController overlay(std::make_unique<FakeOverlayNative>(true));
    QQuickWindow control;
    QQuickWindow overlay_win;
    control.resize(640, 480);
    overlay_win.resize(320, 140);
    control.show();
    QVERIFY(overlay.attach(&overlay_win, &control));
    QVERIFY(overlay.showOverlay());
    QVERIFY(overlay.visible());

    beatglass::desktop::TrayController::Options opts;
    opts.settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("actions.ini")),
                                                QSettings::IniFormat);
    opts.tray_available_override = true;
    opts.url_opener = [&opened_url](const QUrl& url) {
      opened_url = url;
      return true;
    };
    opts.quit_handler = [&quit_calls] { ++quit_calls; };

    beatglass::desktop::TrayController controller(std::move(opts));
    controller.attach(&control, &overlay);
    QVERIFY(controller.showTrayIcon());
    controller.setCloseToTray(true);
    QVERIFY(controller.shouldHideOnClose());

    // Verify expected menu structure (Open, Toggle Overlay, sep, GitHub, sep, Quit).
    QVERIFY(controller.contextMenu() != nullptr);
    const auto actions = controller.contextMenu()->actions();
    QCOMPARE(actions.size(), 6);
    QCOMPARE(actions.at(0), controller.openAction());
    QCOMPARE(actions.at(1), controller.toggleOverlayAction());
    QVERIFY(actions.at(2)->isSeparator());
    QCOMPARE(actions.at(3), controller.githubAction());
    QVERIFY(actions.at(4)->isSeparator());
    QCOMPARE(actions.at(5), controller.quitAction());

    // Open GitHub Repository
    QCOMPARE(controller.githubAction()->text(), QStringLiteral("Open GitHub Repository"));
    controller.githubAction()->trigger();
    QCOMPARE(opened_url, QUrl(QStringLiteral("https://github.com/zfogg/beatglass")));

    // Quit Beatglass
    QCOMPARE(controller.quitAction()->text(), QStringLiteral("Quit Beatglass"));
    controller.quitAction()->trigger();
    QCOMPARE(quit_calls, 1);
    QVERIFY(!overlay.visible());
    QVERIFY(!controller.trayVisible());
    QVERIFY(!controller.shouldHideOnClose());
  }
};

QTEST_MAIN(TrayControllerTest)
#include "tray_controller_test.moc"
