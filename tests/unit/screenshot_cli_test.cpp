#include "screenshot_cli.hpp"
#include <QtTest/QtTest>
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <cstdint>
#include <memory>
#endif

using beatglass::desktop::DesktopCliOptions;
using beatglass::desktop::desktop_cli_usage;
using beatglass::desktop::parse_desktop_cli;
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
using beatglass::desktop::ScreenshotCapturePlan;
using beatglass::desktop::ScreenshotCaptureSession;
using beatglass::desktop::ScreenshotEnvironment;
using beatglass::desktop::ScreenshotPlatform;
using beatglass::desktop::ScreenshotTarget;
using beatglass::desktop::capture_window_png;
using beatglass::desktop::default_screenshot_filename;
using beatglass::desktop::format_screenshot_delay;
using beatglass::desktop::is_usable_shell_cwd;
using beatglass::desktop::parse_screenshot_delay_ns;
using beatglass::desktop::resolve_screenshot_path;
using beatglass::desktop::resolve_screenshot_schedule;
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
      "  id: root\n"
      "  visible: true\n"
      "  width: " + QByteArray::number(width) + "\n"
      "  height: " + QByteArray::number(height) + "\n"
      "  color: \"" + colorHex + "\"\n"
      "  Rectangle {\n"
      "    anchors.fill: parent\n"
      "    color: root.color\n"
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
#endif // BEATGLASS_SCREENSHOT_CLI_ENABLED

class ScreenshotCliTest final : public QObject {
  Q_OBJECT
private slots:
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  void parsesScreenshotDelayFormatsAndRejectsInvalidSyntax() {
    struct ValidCase {
      const char* input;
      std::int64_t expected_ns;
    };
    const ValidCase validCases[] = {
        {"00:00.00", 0LL},
        {"0:00.0", 0LL},
        {"00:01.5", 1'500'000'000LL},
        {"00:01.50", 1'500'000'000LL},
        {"00:01.000000500", 1'000'000'500LL},
        {"01:30.25", 90'250'000'000LL},
        {"120:59.999999999", 7'259'999'999'999LL},
    };
    for (const auto& tc : validCases) {
      std::int64_t ns = -1;
      QString err;
      QVERIFY2(parse_screenshot_delay_ns(QString::fromLatin1(tc.input), &ns, &err), qPrintable(err));
      QCOMPARE(ns, tc.expected_ns);
    }

    QCOMPARE(format_screenshot_delay(0LL), QStringLiteral("00:00.00"));
    QCOMPARE(format_screenshot_delay(1'500'000'000LL), QStringLiteral("00:01.50"));
    QCOMPARE(format_screenshot_delay(1'000'000'500LL), QStringLiteral("00:01.0000005"));

    const char* invalidCases[] = {
        "",
        "00:60.00",
        "00:99.50",
        "-00:01.00",
        "+00:01.00",
        "00:1.00",
        "00:001.00",
        "00:00.",
        "00:00.1234567890",
        "0000.00",
        "00:00",
        ":00.00",
        "aa:00.00",
        "00:bb.00",
        "00:00.cc",
        " 00:01.00",
        "999999999999999:00.00",
    };
    for (const char* bad : invalidCases) {
      std::int64_t ns = 0;
      QString err;
      QVERIFY2(!parse_screenshot_delay_ns(QString::fromLatin1(bad), &ns, &err), bad);
      QVERIFY2(!err.isEmpty(), bad);
    }
  }

  void parsesBothFlagsThroughSharedLogic() {
    // Verify identical argument semantics for both --screenshot and --screenshot-overlay.
    for (const auto target : {ScreenshotTarget::MainWindow, ScreenshotTarget::Overlay}) {
      const QString flag =
          (target == ScreenshotTarget::Overlay) ? QStringLiteral("--screenshot-overlay")
                                                : QStringLiteral("--screenshot");

      {
        const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QVERIFY(opts.screenshots[0].explicit_path.isEmpty());
        QCOMPARE(opts.screenshots[0].delay_ns, 0LL);
        QVERIFY(opts.has_target(target));
      }
      {
        const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag, QStringLiteral("foo.png")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QCOMPARE(opts.screenshots[0].explicit_path, QStringLiteral("foo.png"));
        QCOMPARE(opts.screenshots[0].delay_ns, 0LL);
      }
      {
        const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag + QStringLiteral("=bar/baz.png")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QCOMPARE(opts.screenshots[0].explicit_path, QStringLiteral("bar/baz.png"));
        QCOMPARE(opts.screenshots[0].delay_ns, 0LL);
      }
      {
        const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag, QStringLiteral("--other")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QVERIFY(opts.screenshots[0].explicit_path.isEmpty());
        QCOMPARE(opts.screenshots[0].delay_ns, 0LL);
      }
      {
        const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag, QStringLiteral("00:02.50")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QVERIFY(opts.screenshots[0].explicit_path.isEmpty());
        QCOMPARE(opts.screenshots[0].delay_ns, 2'500'000'000LL);
        QVERIFY(opts.screenshots[0].has_delay);
      }
      {
        const auto opts = parse_desktop_cli(
            {QStringLiteral("beatglass-desktop"), flag, QStringLiteral("a.png"), QStringLiteral("00:01.25")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QCOMPARE(opts.screenshots[0].explicit_path, QStringLiteral("a.png"));
        QCOMPARE(opts.screenshots[0].delay_ns, 1'250'000'000LL);
      }
      {
        const auto opts = parse_desktop_cli(
            {QStringLiteral("beatglass-desktop"), flag + QStringLiteral("=a.png"), QStringLiteral("00:01.25")});
        QVERIFY(opts.error.isEmpty());
        QCOMPARE(opts.screenshots.size(), std::size_t{1});
        QCOMPARE(opts.screenshots[0].target, target);
        QCOMPARE(opts.screenshots[0].explicit_path, QStringLiteral("a.png"));
        QCOMPARE(opts.screenshots[0].delay_ns, 1'250'000'000LL);
      }
      {
        const auto emptyEq = parse_desktop_cli({QStringLiteral("beatglass-desktop"), flag + QStringLiteral("=")});
        QVERIFY(!emptyEq.error.isEmpty());
      }
      {
        const auto badDelay = parse_desktop_cli(
            {QStringLiteral("beatglass-desktop"), flag, QStringLiteral("a.png"), QStringLiteral("00:60.00")});
        QVERIFY(!badDelay.error.isEmpty());
      }
      {
        const auto badEqDelay = parse_desktop_cli(
            {QStringLiteral("beatglass-desktop"), flag + QStringLiteral("=a.png"), QStringLiteral("not-a-delay")});
        QVERIFY(!badEqDelay.error.isEmpty());
      }
      {
        const auto badSoloDelay = parse_desktop_cli(
            {QStringLiteral("beatglass-desktop"), flag, QStringLiteral("00:60.00")});
        QVERIFY(!badSoloDelay.error.isEmpty());
      }
    }

    // Combined multi-target CLI parsing + --database + --help + --
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                           QStringLiteral("--screenshot"),
                                           QStringLiteral("main0.png"),
                                           QStringLiteral("00:00.00"),
                                           QStringLiteral("--screenshot-overlay=ov0.png"),
                                           QStringLiteral("00:00.00"),
                                           QStringLiteral("--screenshot-overlay"),
                                           QStringLiteral("00:03.50"),
                                           QStringLiteral("--database"),
                                           QStringLiteral("/tmp/bg.sqlite")});
      QVERIFY2(opts.error.isEmpty(), qPrintable(opts.error));
      QCOMPARE(opts.screenshots.size(), std::size_t{3});
      QCOMPARE(opts.screenshots[0].target, ScreenshotTarget::MainWindow);
      QCOMPARE(opts.screenshots[1].target, ScreenshotTarget::Overlay);
      QCOMPARE(opts.screenshots[2].target, ScreenshotTarget::Overlay);
      QCOMPARE(opts.screenshots[2].delay_ns, 3'500'000'000LL);
      QCOMPARE(opts.database_path, QStringLiteral("/tmp/bg.sqlite"));
    }
    {
      const auto opts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--help")});
      QVERIFY(opts.error.isEmpty());
      QVERIFY(opts.show_help);
      QVERIFY(desktop_cli_usage().contains(QStringLiteral("--screenshot")));
      QVERIFY(desktop_cli_usage().contains(QStringLiteral("--screenshot-overlay")));
      QVERIFY(desktop_cli_usage().contains(QStringLiteral("MM:SS.F")));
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

  void validatesDuplicatePathsPerTargetDelaysAndSimultaneousMainOverlay() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    ScreenshotEnvironment env;
    env.is_tty = true;
    env.current_dir = tmp.path();
    env.timestamp = fixed_timestamp();

    // Duplicate path within same flag: a.png vs ./a.png
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("a.png"),
                                          QStringLiteral("00:00.00"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("./a.png"),
                                          QStringLiteral("00:01.00")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY(!sched.ok);
      QVERIFY2(sched.error.contains(QStringLiteral("Duplicate screenshot output path")), qPrintable(sched.error));
    }

    // Duplicate path: a (auto-appends .png) vs a.png
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("a"),
                                          QStringLiteral("00:00.00"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("a.png"),
                                          QStringLiteral("00:01.00")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY(!sched.ok);
      QVERIFY2(sched.error.contains(QStringLiteral("Duplicate screenshot output path")), qPrintable(sched.error));
    }

    // Duplicate path ACROSS --screenshot and --screenshot-overlay is rejected
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("same.png"),
                                          QStringLiteral("00:00.00"),
                                          QStringLiteral("--screenshot-overlay"),
                                          QStringLiteral("./same"),
                                          QStringLiteral("00:00.00")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY(!sched.ok);
      QVERIFY2(sched.error.contains(QStringLiteral("Duplicate screenshot output path")), qPrintable(sched.error));
    }

    // Duplicate delay within --screenshot: 00:01.5 vs 00:01.50
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("a.png"),
                                          QStringLiteral("00:01.5"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("b.png"),
                                          QStringLiteral("00:01.50")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY(!sched.ok);
      QVERIFY2(sched.error.contains(QStringLiteral("Duplicate screenshot delay")), qPrintable(sched.error));
    }

    // Duplicate delay within --screenshot-overlay: two bare --screenshot-overlay (both 00:00.00)
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot-overlay"),
                                          QStringLiteral("--screenshot-overlay")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY(!sched.ok);
      QVERIFY2(sched.error.contains(QStringLiteral("Duplicate screenshot delay")), qPrintable(sched.error));
    }

    // Simultaneous --screenshot + --screenshot-overlay at the SAME timestamp into distinct files is ALLOWED!
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("main.png"),
                                          QStringLiteral("00:01.00"),
                                          QStringLiteral("--screenshot-overlay"),
                                          QStringLiteral("overlay.png"),
                                          QStringLiteral("00:01.00")});
      QVERIFY2(cli.error.isEmpty(), qPrintable(cli.error));
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY2(sched.ok, qPrintable(sched.error));
      QCOMPARE(sched.shots.size(), std::size_t{2});
      QVERIFY(sched.has_target(ScreenshotTarget::MainWindow));
      QVERIFY(sched.has_target(ScreenshotTarget::Overlay));
      QCOMPARE(sched.shots[0].delay_ns, 1'000'000'000LL);
      QCOMPARE(sched.shots[1].delay_ns, 1'000'000'000LL);
    }

    // Simultaneous bare --screenshot --screenshot-overlay uses distinct default filenames and succeeds!
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("--screenshot-overlay")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY2(sched.ok, qPrintable(sched.error));
      QCOMPARE(sched.shots.size(), std::size_t{2});
      QCOMPARE(sched.shots[0].output_path,
               QDir::cleanPath(tmp.filePath(QStringLiteral("beatglass-screenshot-20261228-094512.png"))));
      QCOMPARE(sched.shots[1].output_path,
               QDir::cleanPath(tmp.filePath(QStringLiteral("beatglass-overlay-screenshot-20261228-094512.png"))));
    }

    // Multi-shot omitted filenames sorted ascending with distinct delay tags
    {
      const auto cli = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("00:02.50"),
                                          QStringLiteral("--screenshot"),
                                          QStringLiteral("00:00.00"),
                                          QStringLiteral("--screenshot-overlay"),
                                          QStringLiteral("00:01.25")});
      const auto sched = resolve_screenshot_schedule(cli, env);
      QVERIFY2(sched.ok, qPrintable(sched.error));
      QCOMPARE(sched.shots.size(), std::size_t{3});
      QCOMPARE(sched.shots[0].target, ScreenshotTarget::MainWindow);
      QCOMPARE(sched.shots[0].delay_ns, 0LL);
      QCOMPARE(sched.shots[0].output_path,
               QDir::cleanPath(tmp.filePath(QStringLiteral("beatglass-screenshot-20261228-094512-00m00.00s.png"))));
      QCOMPARE(sched.shots[1].target, ScreenshotTarget::Overlay);
      QCOMPARE(sched.shots[1].delay_ns, 1'250'000'000LL);
      QCOMPARE(sched.shots[1].output_path,
               QDir::cleanPath(
                   tmp.filePath(QStringLiteral("beatglass-overlay-screenshot-20261228-094512-00m01.25s.png"))));
      QCOMPARE(sched.shots[2].target, ScreenshotTarget::MainWindow);
      QCOMPARE(sched.shots[2].delay_ns, 2'500'000'000LL);
      QCOMPARE(sched.shots[2].output_path,
               QDir::cleanPath(tmp.filePath(QStringLiteral("beatglass-screenshot-20261228-094512-00m02.50s.png"))));
    }
  }

  void enforcesPngOnlyFormatAndAppendsPngWhenExtensionOmitted() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    ScreenshotEnvironment env;
    env.current_dir = tmp.path();
    env.timestamp = fixed_timestamp();

    const auto noExt = resolve_screenshot_path(QStringLiteral("my_capture"), env, ScreenshotTarget::MainWindow);
    QVERIFY(noExt.ok);
    QCOMPARE(noExt.path, QDir::cleanPath(tmp.filePath(QStringLiteral("my_capture.png"))));

    const auto dottedDirNoExt = resolve_screenshot_path(QStringLiteral("v1.0/shot"), env, ScreenshotTarget::Overlay);
    QVERIFY(dottedDirNoExt.ok);
    QCOMPARE(dottedDirNoExt.path, QDir::cleanPath(tmp.filePath(QStringLiteral("v1.0/shot.png"))));
    QVERIFY(QFileInfo(tmp.filePath(QStringLiteral("v1.0"))).isDir());

    const auto upperPng = resolve_screenshot_path(QStringLiteral("UPPER.PNG"), env, ScreenshotTarget::MainWindow);
    QVERIFY(upperPng.ok);
    QCOMPARE(upperPng.path, QDir::cleanPath(tmp.filePath(QStringLiteral("UPPER.PNG"))));

    for (const QString& badName : {QStringLiteral("shot.jpg"),
                                   QStringLiteral("shot.jpeg"),
                                   QStringLiteral("shot.bmp"),
                                   QStringLiteral("shot.webp"),
                                   QStringLiteral("shot.gif"),
                                   QStringLiteral("shot.png.jpg")}) {
      const auto rejected = resolve_screenshot_path(badName, env, ScreenshotTarget::MainWindow);
      QVERIFY2(!rejected.ok, qPrintable(badName));
      QVERIFY2(rejected.error.contains(QStringLiteral(".png")), qPrintable(rejected.error));
    }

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

    const auto nested = resolve_screenshot_path(QStringLiteral("nested/sub/capture.png"), env);
    QVERIFY(nested.ok);
    QCOMPARE(nested.path, QDir::cleanPath(tmp.filePath(QStringLiteral("nested/sub/capture.png"))));
    QVERIFY(QFileInfo(tmp.filePath(QStringLiteral("nested/sub"))).isDir());

    const QString existingDir = tmp.filePath(QStringLiteral("existing_shots"));
    QVERIFY(QDir().mkpath(existingDir));
    const auto inDirMain = resolve_screenshot_path(existingDir, env, ScreenshotTarget::MainWindow);
    QVERIFY(inDirMain.ok);
    QCOMPARE(inDirMain.path,
             QDir::cleanPath(QDir(existingDir).filePath(QStringLiteral("beatglass-screenshot-20261228-094512.png"))));

    const auto inDirOverlay = resolve_screenshot_path(existingDir, env, ScreenshotTarget::Overlay);
    QVERIFY(inDirOverlay.ok);
    QCOMPARE(inDirOverlay.path,
             QDir::cleanPath(
                 QDir(existingDir).filePath(QStringLiteral("beatglass-overlay-screenshot-20261228-094512.png"))));

    const QString trailingDir = tmp.filePath(QStringLiteral("new_dir")) + QLatin1Char('/');
    const auto fromTrailing = resolve_screenshot_path(trailingDir, env, ScreenshotTarget::MainWindow);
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

    const auto shellResult = resolve_screenshot_path(QString{}, env, ScreenshotTarget::MainWindow);
    QVERIFY(shellResult.ok);
    QCOMPARE(shellResult.path, QStringLiteral("/home/dj/sets/beatglass-screenshot-20261228-094512.png"));

    env.is_tty = false;
    env.has_shell_env = true;
    const auto shellEnvResult = resolve_screenshot_path(QString{}, env, ScreenshotTarget::Overlay);
    QVERIFY(shellEnvResult.ok);
    QCOMPARE(shellEnvResult.path, QStringLiteral("/home/dj/sets/beatglass-overlay-screenshot-20261228-094512.png"));

    env.current_dir = QStringLiteral("/");
    env.is_dir_writable = [](const QString&) { return true; };
    const auto rootFallback = resolve_screenshot_path(QString{}, env, ScreenshotTarget::MainWindow);
    QVERIFY(rootFallback.ok);
    QCOMPARE(rootFallback.path,
             QStringLiteral("/home/dj/Pictures/Screenshots/beatglass-screenshot-20261228-094512.png"));

    env.platform = ScreenshotPlatform::MacOS;
    env.current_dir = QStringLiteral("/Applications/Beatglass.app/Contents/MacOS");
    env.desktop_dir = QStringLiteral("/Users/dj/Desktop");
    env.pictures_dir = QStringLiteral("/Users/dj/Pictures");
    const auto bundleFallback = resolve_screenshot_path(QString{}, env, ScreenshotTarget::MainWindow);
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

    const QString expectedFile = default_screenshot_filename(fixed_timestamp(), ScreenshotTarget::MainWindow);

    // Linux: Pictures/Screenshots -> Pictures -> home -> temp
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/user/Pictures/Screenshots")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/user/Pictures"), QStringLiteral("/tmp")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Linux, {QStringLiteral("/tmp")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/tmp/") + expectedFile);
    }

    // Windows: Pictures/Screenshots -> Pictures
    {
      auto env = make_env(ScreenshotPlatform::Windows, {QStringLiteral("/user/Pictures/Screenshots")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::Windows, {QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }

    // macOS: Pictures/Screenshots -> Desktop -> Pictures
    {
      auto env = make_env(ScreenshotPlatform::MacOS, {QStringLiteral("/user/Pictures/Screenshots"),
                                                      QStringLiteral("/user/Desktop")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/Screenshots/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::MacOS,
                          {QStringLiteral("/user/Desktop"), QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Desktop/") + expectedFile);
    }
    {
      auto env = make_env(ScreenshotPlatform::MacOS, {QStringLiteral("/user/Pictures")});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(res.ok);
      QCOMPARE(res.path, QStringLiteral("/user/Pictures/") + expectedFile);
    }

    // Failure when nothing is writable
    {
      auto env = make_env(ScreenshotPlatform::Linux, {});
      const auto res = resolve_screenshot_path(QString{}, env);
      QVERIFY(!res.ok);
      QVERIFY(!res.error.isEmpty());
    }
  }

  void capturesTimedSeparateMainAndOverlayShotsIncludingSimultaneousTimestamp() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    QQmlEngine engine;
    auto mainWin = create_test_qml_window(engine, "#1e88e5", 320, 200);
    auto overlayWin = create_test_qml_window(engine, "#43a047", 180, 90);
    QVERIFY(mainWin != nullptr);
    QVERIFY(overlayWin != nullptr);

    const QString main0Path = tmp.filePath(QStringLiteral("main0.png"));
    const QString overlay0Path = tmp.filePath(QStringLiteral("overlay0.png"));
    const QString main1Path = tmp.filePath(QStringLiteral("main1.png"));
    const QString overlay1Path = tmp.filePath(QStringLiteral("overlay1.png"));

    ScreenshotCapturePlan plan;
    plan.main_window = mainWin.get();
    plan.overlay_window = overlayWin.get();
    // Pass out of order, with simultaneous main+overlay at t=0 and t=150ms.
    plan.shots.push_back({ScreenshotTarget::MainWindow, main1Path, 150'000'000LL});
    plan.shots.push_back({ScreenshotTarget::Overlay, overlay1Path, 150'000'000LL});
    plan.shots.push_back({ScreenshotTarget::MainWindow, main0Path, 0LL});
    plan.shots.push_back({ScreenshotTarget::Overlay, overlay0Path, 0LL});

    ScreenshotCaptureSession session(std::move(plan), 10, 200);
    QSignalSpy finishedSpy(&session, &ScreenshotCaptureSession::finished);
    QStringList captureOrder;
    QList<qint64> captureTimesNs;
    QElapsedTimer testClock;

    QObject::connect(&session, &ScreenshotCaptureSession::shotCaptured, &session,
                     [&](const QString& savedPath) {
                       if (!testClock.isValid()) testClock.start();
                       captureOrder.append(savedPath);
                       captureTimesNs.append(testClock.nsecsElapsed());
                       // Mutate both windows after t=0 captures finish so t=150ms verifies fresh grabs.
                       if (savedPath == overlay0Path) {
                         mainWin->setColor(QColor(0xe5, 0x39, 0x35));
                         overlayWin->setColor(QColor(0xfb, 0x8c, 0x00));
                         mainWin->requestUpdate();
                         overlayWin->requestUpdate();
                       }
                     });

    session.start();

    QVERIFY(finishedSpy.wait(4000));
    QCOMPARE(finishedSpy.count(), 1);
    const QList<QVariant> args = finishedSpy.takeFirst();
    QVERIFY2(args.at(0).toBool(), qPrintable(args.at(2).toString()));

    const QStringList expectedOrder{main0Path, overlay0Path, main1Path, overlay1Path};
    QCOMPARE(captureOrder, expectedOrder);
    QCOMPARE(args.at(1).toStringList(), expectedOrder);

    // Verify chronological spacing between t=0 and t=150ms shots.
    QCOMPARE(captureTimesNs.size(), 4);
    QVERIFY(captureTimesNs[2] - captureTimesNs[0] >= 130'000'000LL);
    QVERIFY(captureTimesNs[3] - captureTimesNs[0] >= 130'000'000LL);

    const int expectedMainW = qRound(320 * mainWin->effectiveDevicePixelRatio());
    const int expectedMainH = qRound(200 * mainWin->effectiveDevicePixelRatio());
    const int expectedOverlayW = qRound(180 * overlayWin->effectiveDevicePixelRatio());
    const int expectedOverlayH = qRound(90 * overlayWin->effectiveDevicePixelRatio());

    auto verifyPng = [](const QString& path, int expectedW, int expectedH, QColor expectedColor) {
      QImage img;
      QVERIFY2(img.load(path, "PNG"), qPrintable(path));
      QCOMPARE(img.width(), expectedW);
      QCOMPARE(img.height(), expectedH);
      const QColor center = img.pixelColor(expectedW / 2, expectedH / 2);
      QCOMPARE(center.red(), expectedColor.red());
      QCOMPARE(center.green(), expectedColor.green());
      QCOMPARE(center.blue(), expectedColor.blue());
    };

    // Each file contains ONLY its target window (no compositing / no black border).
    verifyPng(main0Path, expectedMainW, expectedMainH, QColor(0x1e, 0x88, 0xe5));
    verifyPng(overlay0Path, expectedOverlayW, expectedOverlayH, QColor(0x43, 0xa0, 0x47));
    verifyPng(main1Path, expectedMainW, expectedMainH, QColor(0xe5, 0x39, 0x35));
    verifyPng(overlay1Path, expectedOverlayW, expectedOverlayH, QColor(0xfb, 0x8c, 0x00));
  }

  void capturesMainOnlyWithoutRequiringOverlayWindow() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());

    QQmlEngine engine;
    auto mainWin = create_test_qml_window(engine, "#8e24aa", 240, 160);
    QVERIFY(mainWin != nullptr);

    const QString mainPath = tmp.filePath(QStringLiteral("main_only.png"));
    ScreenshotCapturePlan plan;
    plan.main_window = mainWin.get();
    plan.overlay_window = nullptr; // Overlay not needed when only MainWindow is scheduled!
    plan.shots.push_back({ScreenshotTarget::MainWindow, mainPath, 0LL});

    ScreenshotCaptureSession session(std::move(plan), 10, 200);
    QSignalSpy finishedSpy(&session, &ScreenshotCaptureSession::finished);
    session.start();

    QVERIFY(finishedSpy.wait(3000));
    QCOMPARE(finishedSpy.count(), 1);
    const QList<QVariant> args = finishedSpy.takeFirst();
    QVERIFY2(args.at(0).toBool(), qPrintable(args.at(2).toString()));

    QImage img;
    QVERIFY(img.load(mainPath, "PNG"));
    QCOMPARE(img.width(), qRound(240 * mainWin->effectiveDevicePixelRatio()));
    QCOMPARE(img.height(), qRound(160 * mainWin->effectiveDevicePixelRatio()));
    const QColor center = img.pixelColor(img.width() / 2, img.height() / 2);
    QCOMPARE(center.red(), 0x8e);
    QCOMPARE(center.green(), 0x24);
    QCOMPARE(center.blue(), 0xaa);
  }

  void reportsErrorWhenTargetWindowIsMissing() {
    QString err;
    QVERIFY(!capture_window_png(nullptr, QStringLiteral("/tmp/unused.png"), &err));
    QVERIFY(!err.isEmpty());

    ScreenshotCapturePlan plan;
    plan.main_window = nullptr;
    plan.overlay_window = nullptr;
    plan.shots.push_back({ScreenshotTarget::MainWindow, QStringLiteral("/tmp/unused.png"), 0LL});

    ScreenshotCaptureSession session(std::move(plan), 10, 100);
    QSignalSpy finishedSpy(&session, &ScreenshotCaptureSession::finished);
    session.start();

    QCOMPARE(finishedSpy.count(), 1);
    const QList<QVariant> args = finishedSpy.takeFirst();
    QVERIFY(!args.at(0).toBool());
    QVERIFY(!args.at(2).toString().isEmpty());
  }
#else
  void rejectsScreenshotFlagsInNonDebugBuildsAndPreservesDatabaseAndHelp() {
    for (const QStringList& argv : QList<QStringList>{
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot"), QStringLiteral("foo.png")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot=foo.png")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot"), QStringLiteral("00:01.00")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot-overlay")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot-overlay"), QStringLiteral("bar.png")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot-overlay=bar.png")},
             {QStringLiteral("beatglass-desktop"), QStringLiteral("--screenshot-overlay"), QStringLiteral("00:01.00")},
         }) {
      const auto opts = parse_desktop_cli(argv);
      QVERIFY2(!opts.error.isEmpty(), qPrintable(argv.join(QLatin1Char(' '))));
      QVERIFY2(opts.error.contains(QStringLiteral("debug builds")), qPrintable(opts.error));
      QVERIFY(!opts.has_screenshot_request());
    }

    const auto dbOpts = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                           QStringLiteral("--database"),
                                           QStringLiteral("/tmp/bg.sqlite")});
    QVERIFY(dbOpts.error.isEmpty());
    QCOMPARE(dbOpts.database_path, QStringLiteral("/tmp/bg.sqlite"));
    QVERIFY(!dbOpts.has_screenshot_request());

    const auto helpOpts = parse_desktop_cli({QStringLiteral("beatglass-desktop"), QStringLiteral("--help")});
    QVERIFY(helpOpts.error.isEmpty());
    QVERIFY(helpOpts.show_help);
    const QString usage = desktop_cli_usage();
    QVERIFY(usage.contains(QStringLiteral("--database")));
    QVERIFY(usage.contains(QStringLiteral("--help")));
    QVERIFY(!usage.contains(QStringLiteral("--screenshot")));
    QVERIFY(!usage.contains(QStringLiteral("--screenshot-overlay")));

    const auto passthrough = parse_desktop_cli({QStringLiteral("beatglass-desktop"),
                                                QStringLiteral("--"),
                                                QStringLiteral("--screenshot"),
                                                QStringLiteral("ignored.png")});
    QVERIFY(passthrough.error.isEmpty());
    QVERIFY(!passthrough.has_screenshot_request());
  }
#endif // BEATGLASS_SCREENSHOT_CLI_ENABLED
};

QTEST_MAIN(ScreenshotCliTest)
#include "screenshot_cli_test.moc"
