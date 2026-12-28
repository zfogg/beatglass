#include "screenshot_cli.hpp"
#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <memory>

using beatglass::desktop::DesktopCliOptions;
using beatglass::desktop::ScreenshotCapturePlan;
using beatglass::desktop::ScreenshotCaptureSession;
using beatglass::desktop::ScreenshotEnvironment;
using beatglass::desktop::ScreenshotPlatform;
using beatglass::desktop::compose_screenshot_canvas;
using beatglass::desktop::default_screenshot_filename;
using beatglass::desktop::desktop_cli_usage;
using beatglass::desktop::is_usable_shell_cwd;
using beatglass::desktop::parse_desktop_cli;
using beatglass::desktop::resolve_screenshot_path;
using beatglass::desktop::save_screenshot_image;

namespace {
QDateTime fixed_timestamp() {
  return QDateTime(QDate(2026, 12, 28), QTime(9, 45, 12));
}

std::unique_ptr<QQuickWindow> create_test_qml_window(QQmlEngine& engine,
                                                     const QByteArray& colorHex,
                                                     int width,
                                                     int height) {
  QQmlComponent component(&engine);
  const QByteArray qml =
      "import QtQuick\n"
      "Window {\n"
      "  visible: true\n"
      "  width: " + QByteArray::number(width) + "\n"
      "  height: " + QByteArray::number(height) + "\n"
      "  color: \"" + colorHex + "\"\n"
      "  Rectangle {\n"
      "    anchors.centerIn: parent\n"
      "    width: parent.width / 2\n"
      "    height: parent.height / 2\n"
      "    color: \"" + colorHex + "\"\n"
      "  }\n"
      "}\n";
  component.setData(qml, QUrl(QStringLiteral("qrc:/test_screenshot_window.qml")));
  if (!component.isReady()) {
    qWarning() << component.errors();
    return nullptr;
  }
  std::unique_ptr<QObject> obj(component.create());
  auto* window = qobject_cast<QQuickWindow*>(obj.get());
  if (!window) return nullptr;
  obj.release();
  return std::unique_ptr<QQuickWindow>(window);
}
} // namespace

class ScreenshotCliTest final : public QObject {
  Q_OBJECT
private slots:
  void parsesScreenshotFlagVariants() {
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.main_screenshot.enabled);
      QVERIFY(opts.main_screenshot.explicit_path.isEmpty());
      QVERIFY(!opts.overlay_screenshot.enabled);
      QVERIFY(opts.has_screenshot_request());
    }
    {
      const auto opts = parse_desktop_cli(
          {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot"), QStringLiteral("foo.png")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.main_screenshot.enabled);
      QCOMPARE(opts.main_screenshot.explicit_path, QStringLiteral("foo.png"));
    }
    {
      const auto opts = parse_desktop_cli(
          {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot=bar/baz.png")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.main_screenshot.enabled);
      QCOMPARE(opts.main_screenshot.explicit_path, QStringLiteral("bar/baz.png"));
    }
    {
      const auto opts = parse_desktop_cli(
          {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot"), QStringLiteral("--other")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.main_screenshot.enabled);
      QVERIFY(opts.main_screenshot.explicit_path.isEmpty());
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                           QStringLiteral("--screenshot"),
                                           QStringLiteral("--database"),
                                           QStringLiteral("/tmp/bg.sqlite"),
                                           QStringLiteral("--screenshot-overlay=overlay.png")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.main_screenshot.enabled);
      QVERIFY(opts.main_screenshot.explicit_path.isEmpty());
      QCOMPARE(opts.database_path, QStringLiteral("/tmp/bg.sqlite"));
      QVERIFY(opts.overlay_screenshot.enabled);
      QCOMPARE(opts.overlay_screenshot.explicit_path, QStringLiteral("overlay.png"));
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                           QStringLiteral("--screenshot-overlay"),
                                           QStringLiteral("--other")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(!opts.main_screenshot.enabled);
      QVERIFY(opts.overlay_screenshot.enabled);
      QVERIFY(opts.overlay_screenshot.explicit_path.isEmpty());
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--help")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.show_help);
      QVERIFY(desktop_cli_usage().contains(QStringLiteral("--screenshot")));
      QVERIFY(desktop_cli_usage().contains(QStringLiteral("--screenshot-overlay")));
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot=")});
      QVERIFY(!opts.error.isEmpty());
    }
    {
      const auto opts =
          parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot-overlay=")});
      QVERIFY(!opts.error.isEmpty());
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                           QStringLiteral("--"),
                                           QStringLiteral("--screenshot"),
                                           QStringLiteral("ignored.png")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(!opts.has_screenshot_request());
    }
  }

  void enforcesPngOnlyFormatAndAppendsPngWhenExtensionOmitted() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    ScreenshotEnvironment env;
    env.current_dir = tmp.path();
    env.timestamp = fixed_timestamp();

    // Missing extension -> automatically appends .png.
    const auto noExt = resolve_screenshot_path(QStringLiteral("my_capture"), env, false);
    QVERIFY(noExt.ok);
    QCOMPARE(noExt.path, QDir::cleanPath(tmp.filePath(QStringLiteral("my_capture.png"))));

    // Dot in parent directory but no extension on basename -> appends .png.
    const auto dottedDirNoExt = resolve_screenshot_path(QStringLiteral("v1.0/shot"), env, false);
    QVERIFY(dottedDirNoExt.ok);
    QCOMPARE(dottedDirNoExt.path, QDir::cleanPath(tmp.filePath(QStringLiteral("v1.0/shot.png"))));
    QVERIFY(QFileInfo(tmp.filePath(QStringLiteral("v1.0"))).isDir());

    // Uppercase .PNG is accepted.
    const auto upperPng = resolve_screenshot_path(QStringLiteral("UPPER.PNG"), env, false);
    QVERIFY(upperPng.ok);
    QCOMPARE(upperPng.path, QDir::cleanPath(tmp.filePath(QStringLiteral("UPPER.PNG"))));

    // Explicit non-.png extensions are rejected with a clear error.
    for (const QString& badName : {QStringLiteral("shot.jpg"),
                                   QStringLiteral("shot.jpeg"),
                                   QStringLiteral("shot.bmp"),
                                   QStringLiteral("shot.webp"),
                                   QStringLiteral("shot.gif"),
                                   QStringLiteral("shot.png.jpg")}) {
      const auto rejected = resolve_screenshot_path(badName, env, false);
      QVERIFY2(!rejected.ok, qPrintable(badName));
      QVERIFY2(rejected.error.contains(QStringLiteral(".png")), qPrintable(rejected.error));
    }

    // Defense-in-depth: save_screenshot_image also rejects non-.png paths.
    QImage sample(16, 16, QImage::Format_ARGB32_Premultiplied);
    sample.fill(Qt::red);
    QString saveErr;
    QVERIFY(!save_screenshot_image(sample, tmp.filePath(QStringLiteral("direct.jpg")), &saveErr));
    QVERIFY(saveErr.contains(QStringLiteral(".png")));
    QVERIFY(!QFileInfo::exists(tmp.filePath(QStringLiteral("direct.jpg"))));
  }

  void resolvesExplicitFileDirectoryAndMissingParents() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    ScreenshotEnvironment env;
    env.current_dir = tmp.path();
    env.timestamp = fixed_timestamp();

    // Explicit relative file inside non-existent nested parent dirs.
    const auto nested = resolve_screenshot_path(QStringLiteral("nested/sub/capture.png"), env, false);
    QVERIFY(nested.ok);
    QCOMPARE(nested.path, QDir::cleanPath(tmp.filePath(QStringLiteral("nested/sub/capture.png"))));
    QVERIFY(QFileInfo(tmp.filePath(QStringLiteral("nested/sub"))).isDir());

    // Explicit existing directory writes timestamped PNG inside it.
    const QString existingDir = tmp.filePath(QStringLiteral("existing_shots"));
    QVERIFY(QDir().mkpath(existingDir));
    const auto inDir = resolve_screenshot_path(existingDir, env, false);
    QVERIFY(inDir.ok);
    QCOMPARE(inDir.path,
             QDir::cleanPath(QDir(existingDir).filePath(QStringLiteral("beatglass-screenshot-20261228-094512.png"))));

    // Explicit overlay directory uses distinct overlay filename.
    const auto inDirOverlay = resolve_screenshot_path(existingDir, env, true);
    QVERIFY(inDirOverlay.ok);
    QCOMPARE(inDirOverlay.path,
             QDir::cleanPath(
                 QDir(existingDir).filePath(QStringLiteral("beatglass-overlay-screenshot-20261228-094512.png"))));

    // Trailing slash creates directory and places timestamped PNG inside it.
    const QString trailingDir = tmp.filePath(QStringLiteral("new_dir")) + QLatin1Char('/');
    const auto fromTrailing = resolve_screenshot_path(trailingDir, env, false);
    QVERIFY(fromTrailing.ok);
    QVERIFY(QFileInfo(tmp.filePath(QStringLiteral("new_dir"))).isDir());
    QCOMPARE(fromTrailing.path,
             QDir::cleanPath(
                 QDir(tmp.filePath(QStringLiteral("new_dir")))
                     .filePath(QStringLiteral("beatglass-screenshot-20261228-094512.png"))));
  }

  void prefersShellCwdWhenWritableAndRejectsRootOrBundleRoots() {
    QVERIFY(!is_usable_shell_cwd(QStringLiteral("/")));
    QVERIFY(!is_usable_shell_cwd(QStringLiteral("C:/")));
    QVERIFY(!is_usable_shell_cwd(QStringLiteral("C:\\")));
    QVERIFY(!is_usable_shell_cwd(QStringLiteral("/Applications/Beatglass.app")));
    QVERIFY(!is_usable_shell_cwd(QStringLiteral("/Applications/Beatglass.app/Contents/MacOS")));
    QVERIFY(is_usable_shell_cwd(QStringLiteral("/home/dj/sets")));

    ScreenshotEnvironment env;
    env.is_tty = true;
    env.has_shell_env = false;
    env.current_dir = QStringLiteral("/home/dj/sets");
    env.pictures_dir = QStringLiteral("/home/dj/Pictures");
    env.home_dir = QStringLiteral("/home/dj");
    env.temp_dir = QStringLiteral("/tmp");
    env.platform = ScreenshotPlatform::Linux;
    env.timestamp = fixed_timestamp();
    env.is_existing_dir = [](const QString&) { return false; };
    env.ensure_dir_exists = [](const QString&) { return true; };
    env.is_dir_writable = [](const QString& p) { return p == QStringLiteral("/home/dj/sets"); };

    const auto shellResult = resolve_screenshot_path(QString{}, env, false);
    QVERIFY(shellResult.ok);
    QCOMPARE(shellResult.path, QStringLiteral("/home/dj/sets/beatglass-screenshot-20261228-094512.png"));

    // Shell env without tty also uses writable cwd.
    env.is_tty = false;
    env.has_shell_env = true;
    const auto shellEnvResult = resolve_screenshot_path(QString{}, env, false);
    QVERIFY(shellEnvResult.ok);
    QCOMPARE(shellEnvResult.path, QStringLiteral("/home/dj/sets/beatglass-screenshot-20261228-094512.png"));

    // Root cwd falls back to OS screenshot directory even when invoked from a shell.
    env.current_dir = QStringLiteral("/");
    env.is_dir_writable = [](const QString&) { return true; };
    const auto rootFallback = resolve_screenshot_path(QString{}, env, false);
    QVERIFY(rootFallback.ok);
    QCOMPARE(rootFallback.path,
             QStringLiteral("/home/dj/Pictures/Screenshots/beatglass-screenshot-20261228-094512.png"));

    // macOS app bundle cwd falls back to OS screenshot directory.
    env.platform = ScreenshotPlatform::MacOS;
    env.current_dir = QStringLiteral("/Applications/Beatglass.app/Contents/MacOS");
    env.desktop_dir = QStringLiteral("/Users/dj/Desktop");
    env.pictures_dir = QStringLiteral("/Users/dj/Pictures");
    const auto bundleFallback = resolve_screenshot_path(QString{}, env, false);
    QVERIFY(bundleFallback.ok);
    QCOMPARE(bundleFallback.path,
             QStringLiteral("/Users/dj/Pictures/Screenshots/beatglass-screenshot-20261228-094512.png"));
  }

  void resolvesPlatformFallbacksWhenLaunchedOutsideShell() {
    auto make_env = [](ScreenshotPlatform platform, QSet<QString> writableDirs) {
      ScreenshotEnvironment env;
      env.is_tty = false;
      env.has_shell_env = false;
      env.current_dir = QStringLiteral("/some/writable/cwd");
      env.pictures_dir = QStringLiteral("/user/Pictures");
      env.desktop_dir = QStringLiteral("/user/Desktop");
      env.home_dir = QStringLiteral("/user");
      env.temp_dir = QStringLiteral("/tmp");
      env.platform = platform;
      env.timestamp = fixed_timestamp();
      env.is_existing_dir = [](const QString&) { return false; };
      env.ensure_dir_exists = [writableDirs](const QString& p) { return writableDirs.contains(p); };
      env.is_dir_writable = [writableDirs](const QString& p) { return writableDirs.contains(p); };
      return env;
    };

    const QString expectedFile = default_screenshot_filename(fixed_timestamp(), false);

    // Linux: Pictures/Screenshots -> Pictures -> home -> temp
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/user/Pictures/Screenshots")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/user/Pictures"), QStringLiteral("/tmp")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/tmp")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/tmp/") + expectedFile);
    }

    // Windows: Pictures/Screenshots -> Pictures
    {
      auto env = make_env(ScreenshotPlatform::Windows, {QStringLiteral("/user/Pictures/Screenshots")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Windows, {QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }

    // macOS: Pictures/Screenshots -> Desktop -> Pictures
    {
      auto env = make_env(ScreenshotPlatform::MacOS, {QStringLiteral("/user/Pictures/Screenshots"),
                                                      QStringLiteral("/user/Desktop")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::MacOS,
                          {QStringLiteral("/user/Desktop"), QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Desktop/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::MacOS, {QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }

    // Failure when nothing is writable
    {
      auto env = make_env(ScreenshotPlatform::Linux, {});
      const auto res = resolve_screenshot_path(QString{}, env, false);
      QVERIFY(!res.ok);
      QVERIFY(!res.error.isEmpty());
    }
  }

  void composesMainAndOverlaySideBySideOnSolidBlackCanvas() {
    QImage mainImg(200, 120, QImage::Format_ARGB32_Premultiplied);
    mainImg.fill(QColor(0x1e, 0x88, 0xe5));
    QImage overlayImg(80, 40, QImage::Format_ARGB32_Premultiplied);
    overlayImg.fill(QColor(0x43, 0xa0, 0x47));

    constexpr int pad = 24;
    constexpr int gap = 20;
    const QImage canvas = compose_screenshot_canvas(mainImg, overlayImg, pad, gap);
    QVERIFY(!canvas.isNull());
    QCOMPARE(canvas.width(), pad + 200 + gap + 80 + pad);
    QCOMPARE(canvas.height(), pad + 120 + pad);

    const QColor black(0, 0, 0, 255);
    // Outer corners and margin are solid black (#000000).
    QCOMPARE(canvas.pixelColor(0, 0), black);
    QCOMPARE(canvas.pixelColor(canvas.width() - 1, 0), black);
    QCOMPARE(canvas.pixelColor(0, canvas.height() - 1), black);
    QCOMPARE(canvas.pixelColor(canvas.width() - 1, canvas.height() - 1), black);
    // Gap between main and overlay is solid black.
    QCOMPARE(canvas.pixelColor(pad + 200 + gap / 2, pad + 60), black);
    // Area above vertically centered overlay is solid black.
    QCOMPARE(canvas.pixelColor(pad + 200 + gap + 40, pad + 5), black);
    // Main window pixels sit at (pad, pad).
    QCOMPARE(canvas.pixelColor(pad + 100, pad + 60), QColor(0x1e, 0x88, 0xe5, 255));
    // Overlay window pixels sit vertically centered at (pad + 200 + gap, pad + 40).
    QCOMPARE(canvas.pixelColor(pad + 200 + gap + 40, pad + 60), QColor(0x43, 0xa0, 0x47, 255));

    // Null input fails closed.
    QVERIFY(compose_screenshot_canvas(QImage{}, overlayImg).isNull());
    QVERIFY(compose_screenshot_canvas(mainImg, QImage{}).isNull());
  }

  void capturesOffscreenCompositeAndOverlayToPng() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    QQmlEngine engine;
    auto mainWin = create_test_qml_window(engine, "#1e88e5", 320, 200);
    auto overlayWin = create_test_qml_window(engine, "#43a047", 180, 90);
    QVERIFY(mainWin != nullptr);
    QVERIFY(overlayWin != nullptr);

    const QString compositePath = tmp.filePath(QStringLiteral("composite.png"));
    const QString overlayPath = tmp.filePath(QStringLiteral("overlay.png"));

    ScreenshotCapturePlan plan;
    plan.main_window = mainWin.get();
    plan.overlay_window = overlayWin.get();
    plan.composite_output_path = compositePath;
    plan.overlay_output_path = overlayPath;
    plan.canvas_padding = 24;
    plan.canvas_gap = 20;

    ScreenshotCaptureSession session(std::move(plan), 10, 200);
    QSignalSpy finishedSpy(&session, &ScreenshotCaptureSession::finished);
    session.start();

    QVERIFY(finishedSpy.wait(3000));
    QCOMPARE(finishedSpy.count(), 1);
    const QList<QVariant> args = finishedSpy.takeFirst();
    QVERIFY2(args.at(0).toBool(), qPrintable(args.at(2).toString()));
    const QStringList savedPaths = args.at(1).toStringList();
    QCOMPARE(savedPaths.size(), 2);
    QCOMPARE(savedPaths.at(0), compositePath);
    QCOMPARE(savedPaths.at(1), overlayPath);

    // Standalone overlay PNG verified first (supports both 1x offscreen and HiDPI Wayland/macOS/Windows).
    QImage overlayImg;
    QVERIFY(overlayImg.load(overlayPath, "PNG"));
    const int expectedMainW = qRound(320 * mainWin->effectiveDevicePixelRatio());
    const int expectedMainH = qRound(200 * mainWin->effectiveDevicePixelRatio());
    const int expectedOverlayW = qRound(180 * overlayWin->effectiveDevicePixelRatio());
    const int expectedOverlayH = qRound(90 * overlayWin->effectiveDevicePixelRatio());
    QCOMPARE(overlayImg.width(), expectedOverlayW);
    QCOMPARE(overlayImg.height(), expectedOverlayH);
    const QColor overlayCenter = overlayImg.pixelColor(expectedOverlayW / 2, expectedOverlayH / 2);
    QCOMPARE(overlayCenter.red(), 0x43);
    QCOMPARE(overlayCenter.green(), 0xa0);
    QCOMPARE(overlayCenter.blue(), 0x47);

    QImage compositeImg;
    QVERIFY(compositeImg.load(compositePath, "PNG"));
    QCOMPARE(compositeImg.width(), 24 + expectedMainW + 20 + expectedOverlayW + 24);
    QCOMPARE(compositeImg.height(), 24 + qMax(expectedMainH, expectedOverlayH) + 24);
    // Solid black border & gap
    QCOMPARE(compositeImg.pixelColor(4, 4), QColor(0, 0, 0, 255));
    QCOMPARE(compositeImg.pixelColor(24 + expectedMainW + 10, 24 + expectedMainH / 2), QColor(0, 0, 0, 255));
    // Main window color on the left
    const QColor mainSample = compositeImg.pixelColor(24 + expectedMainW / 2, 24 + expectedMainH / 2);
    QCOMPARE(mainSample.red(), 0x1e);
    QCOMPARE(mainSample.green(), 0x88);
    QCOMPARE(mainSample.blue(), 0xe5);
    // Overlay window color on the right (vertically centered)
    const QColor overlaySample =
        compositeImg.pixelColor(24 + expectedMainW + 20 + expectedOverlayW / 2, compositeImg.height() / 2);
    QCOMPARE(overlaySample.red(), 0x43);
    QCOMPARE(overlaySample.green(), 0xa0);
    QCOMPARE(overlaySample.blue(), 0x47);
  }

  void reportsErrorWhenTargetWindowIsMissing() {
    ScreenshotCapturePlan plan;
    plan.main_window = nullptr;
    plan.overlay_window = nullptr;
    plan.composite_output_path = QStringLiteral("/tmp/unused.png");

    ScreenshotCaptureSession session(std::move(plan), 10, 100);
    QSignalSpy finishedSpy(&session, &ScreenshotCaptureSession::finished);
    session.start();

    QCOMPARE(finishedSpy.count(), 1);
    const QList<QVariant> args = finishedSpy.takeFirst();
    QVERIFY(!args.at(0).toBool());
    QVERIFY(!args.at(2).toString().isEmpty());
  }
};

QTEST_MAIN(ScreenshotCliTest)
#include "screenshot_cli_test.moc"
