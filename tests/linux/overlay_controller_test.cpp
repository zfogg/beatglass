#include "overlay/overlay_controller.hpp"
#include <QQuickWindow>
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
  bool apply(QQuickWindow*, bool clickThrough, QScreen*, const QRect& geometry) override {
    ++apply_count;
    last_click_through = clickThrough;
    last_geometry = geometry;
    return apply_succeeds;
  }
  void reset() noexcept override { ++reset_count; }

  beatglass::platform::OverlayCapabilities caps_;
  bool apply_succeeds{true};
  int probe_count{0};
  int apply_count{0};
  int reset_count{0};
  bool last_click_through{false};
  QRect last_geometry;
};
} // namespace

class LinuxOverlayControllerTest final : public QObject {
  Q_OBJECT
private slots:
  void x11BackendSupportsOverlayClickThroughAndAutoUnlocksOnControlMinimize() {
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

    QVERIFY(controller.attach(&overlay, &control));
    QVERIFY(controller.available());
    QCOMPARE(controller.backendName(), QStringLiteral("X11"));
    QVERIFY(controller.clickThroughSupported());
    QVERIFY(controller.showOverlay());
    QVERIFY(overlay.isVisible());

    QVERIFY(controller.setOpacity(0.1));
    QCOMPARE(controller.opacity(), 0.2);
    QVERIFY(controller.setOpacity(0.85));
    QCOMPARE(controller.opacity(), 0.85);

    QVERIFY(controller.setClickThrough(true));
    QVERIFY(controller.clickThrough());
    QVERIFY(raw->last_click_through);

    control.hide();
    QCoreApplication::processEvents();
    QVERIFY(!controller.clickThrough());
    QVERIFY(!raw->last_click_through);

    QVERIFY(controller.hideOverlay());
    QVERIFY(!overlay.isVisible());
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
