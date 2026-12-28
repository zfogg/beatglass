#include "overlay/overlay_controller.hpp"
#include <QEvent>
#include <QQuickWindow>
#include <QScreen>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <memory>

namespace {
class FakeOverlayNative final : public beatglass::platform::OverlayNative {
public:
  explicit FakeOverlayNative(beatglass::platform::OverlayCapabilities caps)
      : caps_(std::move(caps)) {}

  beatglass::platform::OverlayCapabilities probe(QQuickWindow*) override {
    ++probe_count;
    return caps_;
  }
  bool apply(QQuickWindow*, bool clickThrough, QScreen* screen, const QRect& geometry) override {
    ++apply_count;
    last_click_through = clickThrough;
    last_screen = screen;
    last_geometry = geometry;
    return apply_succeeds;
  }
  bool beginDrag(QQuickWindow*) override {
    ++begin_drag_count;
    return native_drag_supported;
  }
  bool dragToCursor(QQuickWindow*) override {
    ++drag_tick_count;
    return drag_active;
  }
  void endDrag() override { ++end_drag_count; }
  void reset() noexcept override { ++reset_count; }

  beatglass::platform::OverlayCapabilities caps_;
  bool apply_succeeds{true};
  bool native_drag_supported{false};
  bool drag_active{false};
  int probe_count{0};
  int apply_count{0};
  int begin_drag_count{0};
  int drag_tick_count{0};
  int end_drag_count{0};
  int reset_count{0};
  bool last_click_through{false};
  QScreen* last_screen{nullptr};
  QRect last_geometry;
};
} // namespace

class LinuxOverlayControllerTest final : public QObject {
  Q_OBJECT
private slots:
  void x11BackendSupportsOverlayClickThroughAndAutoUnlocksOnMinimizeAndHide() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::linux_x11;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("X11");

    auto fake = std::make_unique<FakeOverlayNative>(caps);
    auto* raw = fake.get();
    QTemporaryDir dir;
    auto settings = std::make_unique<QSettings>(
        dir.filePath(QStringLiteral("overlay.ini")), QSettings::IniFormat);

    beatglass::desktop::OverlayController controller(std::move(fake), nullptr, std::move(settings));
    QQuickWindow control;
    QQuickWindow overlay;
    control.resize(640, 480);
    overlay.resize(320, 140);
    control.show();

    QSignalSpy screens_spy(&controller, &beatglass::desktop::OverlayController::screensChanged);
    QVERIFY(controller.attach(&overlay, &control));
    QCOMPARE(raw->apply_count, 1);
    QCOMPARE(screens_spy.count(), 0);
    QVERIFY(controller.available());
    QCOMPARE(controller.backendName(), QStringLiteral("X11"));
    QVERIFY(controller.clickThroughSupported());
    QVERIFY(controller.showOverlay());
    QCOMPARE(raw->apply_count, 2);
    QVERIFY(overlay.isVisible());

    QVERIFY(controller.setOpacity(0.1));
    QCOMPARE(controller.opacity(), 0.2);
    QVERIFY(controller.setOpacity(0.85));
    QCOMPARE(controller.opacity(), 0.85);

    // Minimize via WindowStateChange (including combined state flags) must unlock click-through.
    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());
    QVERIFY(raw->last_click_through);
    control.setWindowStates(Qt::WindowMinimized | Qt::WindowMaximized);
    QEvent state_change(QEvent::WindowStateChange);
    QCoreApplication::sendEvent(&control, &state_change);
    QVERIFY(!controller.clickThrough());
    QVERIFY(!raw->last_click_through);
    control.setWindowStates(Qt::WindowNoState);

    // Control hide must also unlock click-through.
    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());
    control.hide();
    QCoreApplication::processEvents();
    QVERIFY(!controller.clickThrough());
    QVERIFY(!raw->last_click_through);

    QVERIFY(controller.hideOverlay());
    QVERIFY(!overlay.isVisible());
  }

  void controlDestructionDisablesClickThroughHidesOverlayAndEmitsAvailableChanged() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::linux_x11;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("X11");

    auto fake = std::make_unique<FakeOverlayNative>(caps);
    auto* raw = fake.get();
    beatglass::desktop::OverlayController controller(std::move(fake));
    auto control = std::make_unique<QQuickWindow>();
    QQuickWindow overlay;
    control->resize(640, 480);
    overlay.resize(320, 140);
    control->show();

    QVERIFY(controller.attach(&overlay, control.get()));
    QVERIFY(controller.showOverlay());
    QVERIFY(controller.setClickThrough(true));
    QVERIFY(raw->last_click_through);

    QSignalSpy available_spy(&controller, &beatglass::desktop::OverlayController::availableChanged);
    QSignalSpy click_spy(&controller, &beatglass::desktop::OverlayController::clickThroughChanged);
    const int apply_before = raw->apply_count;

    control.reset();
    QVERIFY(!controller.available());
    QVERIFY(!controller.clickThrough());
    QVERIFY(!overlay.isVisible());
    QVERIFY(!raw->last_click_through);
    QVERIFY(raw->apply_count > apply_before);
    QCOMPARE(click_spy.count(), 1);
    QCOMPARE(available_spy.count(), 1);
  }

  void moveToScreenDoesNotEmitScreensChangedAndUnexposeUnlocksClickThrough() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::linux_wayland_layer_shell;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("Wayland (layer-shell)");

    auto fake = std::make_unique<FakeOverlayNative>(caps);
    auto* raw = fake.get();
    beatglass::desktop::OverlayController controller(std::move(fake));
    QQuickWindow control;
    QQuickWindow overlay;
    control.resize(640, 480);
    overlay.resize(320, 140);
    control.show();

    QVERIFY(controller.attach(&overlay, &control));
    QVERIFY(controller.showOverlay());

    QSignalSpy screens_spy(&controller, &beatglass::desktop::OverlayController::screensChanged);
    QSignalSpy geom_spy(&controller, &beatglass::desktop::OverlayController::geometryChanged);
    QVERIFY(controller.moveToScreen(0));
    QCoreApplication::processEvents();
    QCOMPARE(screens_spy.count(), 0);
    QVERIFY(geom_spy.count() >= 1);

    // Simulate Wayland xdg-shell minimize where control stays visible/WindowNoState
    // but loses expose (!isExposed()) and receives QEvent::Expose.
    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());
    if (!control.isExposed()) {
      QEvent expose_ev(QEvent::Expose);
      QCoreApplication::sendEvent(&control, &expose_ev);
      QVERIFY(!controller.clickThrough());
      QVERIFY(!raw->last_click_through);
    }

    // Native drag terminates when dragToCursor() returns false (e.g. Win32 VK_LBUTTON released).
    raw->native_drag_supported = true;
    raw->drag_active = true;
    QVERIFY(controller.setClickThrough(false));
    QVERIFY(controller.beginDrag());
    controller.dragToCursor();
    QCOMPARE(raw->end_drag_count, 0);
    raw->drag_active = false;
    controller.dragToCursor();
    QCOMPARE(raw->end_drag_count, 1);

    QVERIFY(controller.hideOverlay());
  }

  void legacyMacosGeometrySettingIsRestoredOnAttach() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::macos_appkit;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("AppKit");

    QTemporaryDir dir;
    const QString ini_path = dir.filePath(QStringLiteral("legacy.ini"));
    {
      QSettings writer(ini_path, QSettings::IniFormat);
      writer.setValue(QStringLiteral("overlay/geometry"), QRect(50, 60, 380, 170));
      writer.sync();
    }

    auto settings = std::make_unique<QSettings>(ini_path, QSettings::IniFormat);
    auto fake = std::make_unique<FakeOverlayNative>(caps);
    beatglass::desktop::OverlayController controller(std::move(fake), nullptr, std::move(settings));
    QQuickWindow control;
    QQuickWindow overlay;
    control.show();

    QVERIFY(controller.attach(&overlay, &control));
    QCOMPARE(overlay.size(), QSize(380, 170));
  }

  void waylandLayerShellBackendAppliesGeometryAndMargins() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::linux_wayland_layer_shell;
    caps.available = true;
    caps.click_through_supported = true;
    caps.positioning_supported = true;
    caps.backend_name = QStringLiteral("Wayland (layer-shell)");

    auto fake = std::make_unique<FakeOverlayNative>(caps);
    auto* raw = fake.get();
    beatglass::desktop::OverlayController controller(std::move(fake));
    QQuickWindow control;
    QQuickWindow overlay;
    control.show();

    QVERIFY(controller.attach(&overlay, &control));
    QVERIFY(controller.available());
    QCOMPARE(controller.backendName(), QStringLiteral("Wayland (layer-shell)"));
    QVERIFY(controller.resizeOverlay(360, 160));
    QCOMPARE(raw->last_geometry.size(), QSize(360, 160));
    QVERIFY(controller.hideOverlay());
  }

  void gnomeWaylandFallbackReportsUnavailableAndRefusesClickThrough() {
    beatglass::platform::OverlayCapabilities caps;
    caps.backend = beatglass::platform::OverlayBackendKind::linux_wayland_fallback;
    caps.available = false;
    caps.click_through_supported = false;
    caps.positioning_supported = false;
    caps.backend_name = QStringLiteral("Wayland (compact fallback)");
    caps.diagnostic = QStringLiteral("Compositor does not advertise zwlr_layer_shell_v1");

    auto fake = std::make_unique<FakeOverlayNative>(caps);
    beatglass::desktop::OverlayController controller(std::move(fake));
    QQuickWindow control;
    QQuickWindow overlay;
    control.show();

    QVERIFY(!controller.attach(&overlay, &control));
    QVERIFY(!controller.available());
    QVERIFY(!controller.clickThroughSupported());
    QVERIFY(!controller.diagnostic().isEmpty());
    QVERIFY(!controller.showOverlay());
    QVERIFY(!controller.setClickThrough(true));
    QVERIFY(!controller.clickThrough());
  }

  void realNativeProbeMatchesActiveQtPlatform() {
    auto native = beatglass::platform::make_overlay_native();
    QVERIFY(native != nullptr);
    QQuickWindow overlay;
    const auto caps = native->probe(&overlay);
    const QString platform = QGuiApplication::platformName();
    if (platform == QStringLiteral("xcb")) {
      QCOMPARE(caps.backend, beatglass::platform::OverlayBackendKind::linux_x11);
      QVERIFY(caps.available);
      QVERIFY(caps.click_through_supported);
    } else if (platform.startsWith(QStringLiteral("wayland"))) {
      QVERIFY(caps.backend == beatglass::platform::OverlayBackendKind::linux_wayland_layer_shell ||
              caps.backend == beatglass::platform::OverlayBackendKind::linux_wayland_fallback);
      if (caps.backend == beatglass::platform::OverlayBackendKind::linux_wayland_layer_shell) {
        QVERIFY(caps.available);
        QVERIFY(caps.click_through_supported);
      } else {
        QVERIFY(!caps.available);
        QVERIFY(!caps.diagnostic.isEmpty());
      }
    } else {
      QCOMPARE(caps.backend, beatglass::platform::OverlayBackendKind::unavailable);
      QVERIFY(!caps.available);
    }
  }

  void realNativeWaylandLifecycleWhenAvailable() {
    const QString platform = QGuiApplication::platformName();
    if (!platform.startsWith(QStringLiteral("wayland"))) {
      QSKIP("Live Wayland compositor lifecycle test requires a Wayland session");
    }
    beatglass::desktop::OverlayController controller(beatglass::platform::make_overlay_native());
    QQuickWindow control;
    QQuickWindow overlay;
    control.resize(400, 300);
    overlay.resize(300, 120);
    control.show();
    QCoreApplication::processEvents();

    const bool attached = controller.attach(&overlay, &control);
    if (!attached) {
      QVERIFY(!controller.available());
      QVERIFY(!controller.clickThroughSupported());
      QVERIFY(!controller.setClickThrough(true));
      QVERIFY(!controller.diagnostic().isEmpty());
      return;
    }

    QVERIFY(controller.available());
    QCOMPARE(controller.backendName(), QStringLiteral("Wayland (layer-shell)"));
    QVERIFY(controller.showOverlay());
    QCoreApplication::processEvents();
    QVERIFY(overlay.isVisible());
    QVERIFY(controller.resizeOverlay(340, 150));

    if (QGuiApplication::screens().size() > 1) {
      QSignalSpy screens_spy(&controller, &beatglass::desktop::OverlayController::screensChanged);
      const int target = controller.screenIndex() == 0 ? 1 : 0;
      QVERIFY(controller.moveToScreen(target));
      QCoreApplication::processEvents();
      QCOMPARE(screens_spy.count(), 0);
      QVERIFY(overlay.isVisible());
      QCOMPARE(overlay.screen(), QGuiApplication::screens().at(target));
    }

    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());

    // Verify minimizing the control window on live Wayland auto-unlocks click-through
    // (even though xdg_toplevel.set_minimized does not set Qt::WindowMinimized).
    QTRY_VERIFY_WITH_TIMEOUT(control.isExposed(), 1000);
    control.showMinimized();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.clickThrough(), 1500);

    // Remap control window to also verify hide-based unlock cleanly on Wayland.
    control.hide();
    control.show();
    QTRY_VERIFY_WITH_TIMEOUT(control.isExposed(), 1000);
    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());

    control.hide();
    QCoreApplication::processEvents();
    QVERIFY(!controller.clickThrough());
    QVERIFY(controller.hideOverlay());
    QVERIFY(!overlay.isVisible());
  }
};

QTEST_MAIN(LinuxOverlayControllerTest)
#include "overlay_controller_test.moc"
