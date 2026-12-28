#include "analysis_presentation.hpp"
#include "audio/dj_bridge.hpp"
#include "audio/endpoint_bridge.hpp"
#include "beatglass/capture/source_lifecycle.hpp"
#include "capture_monitor_bridge.hpp"
#include "library_catalog_bridge.hpp"
#include "library_preferences.hpp"
#include "live_presentation.hpp"
#include "metadata.hpp"
#include "overlay/overlay_controller.hpp"
#include "playback_session_bridge.hpp"
#include "screenshot_cli.hpp"
#include "storage_recovery_bridge.hpp"
#include "beatglass/core/telemetry.hpp"
#include "theme_preferences.hpp"
#include "tray_controller.hpp"
#include "visualization_presentation_bridge.hpp"
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
#include "analysis_job_bridge.hpp"
#include "beatglass/library/detail/job_executor.hpp"
#endif
#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <utility>

namespace {

struct DesktopWatchdogState {
  std::atomic<std::int64_t> last_heartbeat_ns{0};
  std::atomic<bool> armed{false};

  static std::int64_t now_ns() noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
  }

  void pulse() noexcept { last_heartbeat_ns.store(now_ns(), std::memory_order_release); }

  static bool snapshot(void* context, beatglass::telemetry::WatchdogObservation* out) noexcept {
    auto* self = static_cast<DesktopWatchdogState*>(context);
    if (!self || !out || !self->armed.load(std::memory_order_acquire)) return false;
    const auto last = self->last_heartbeat_ns.load(std::memory_order_acquire);
    const auto now = now_ns();
    const std::uint64_t age_ns = now > last ? static_cast<std::uint64_t>(now - last) : 0;
    out->blocked_threads = age_ns >= 2000000000ULL ? 1 : 0;
    out->wait_ns = age_ns;
    out->limited = false;
    return true;
  }
};

QtMessageHandler g_previous_qt_handler = nullptr;

void beatglass_qt_message_handler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
  using beatglass::telemetry::LogSeverity;
  if (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) {
    const auto utf8 = message.toUtf8();
    const LogSeverity sev = (type == QtWarningMsg) ? LogSeverity::warn
                            : (type == QtCriticalMsg ? LogSeverity::error : LogSeverity::fatal);
    beatglass::telemetry::log(sev, std::string_view(utf8.constData(), static_cast<std::size_t>(utf8.size())),
                              context.file, context.line, context.function);
  }
  if (g_previous_qt_handler) {
    g_previous_qt_handler(type, context, message);
  }
}

}  // namespace

int main(int argc, char** argv) {
  QStringList rawArgs;
  rawArgs.reserve(argc);
  for (int i = 0; i < argc; ++i) {
    rawArgs.append(QString::fromLocal8Bit(argv[i]));
  }
  const auto preCli = beatglass::desktop::parse_desktop_cli(rawArgs);
  const QString preProgram = rawArgs.isEmpty() ? QStringLiteral("beatglass-desktop") : rawArgs.first();
  if (preCli.show_help) {
    std::cout << beatglass::desktop::desktop_cli_usage(preProgram).toStdString();
    return 0;
  }
  if (!preCli.error.isEmpty()) {
    std::cerr << "error: " << preCli.error.toStdString() << '\n'
              << beatglass::desktop::desktop_cli_usage(preProgram).toStdString();
    return 2;
  }

  DesktopWatchdogState watchdog_state;
  watchdog_state.pulse();

  beatglass::telemetry::TelemetryConfig otel_config;
  otel_config.service_name = "beatglass";
  otel_config.service_version = BEATGLASS_VERSION;
  otel_config.command_name = "beatglass-desktop";
  otel_config.argc = argc;
  otel_config.argv = argv;
  otel_config.watchdog_snapshot = &DesktopWatchdogState::snapshot;
  otel_config.watchdog_context = &watchdog_state;
  beatglass::telemetry::TelemetrySession otel_session(otel_config);
  if (otel_session.is_active()) {
    g_previous_qt_handler = qInstallMessageHandler(&beatglass_qt_message_handler);
  }
  struct QtHandlerGuard {
    bool installed{false};
    ~QtHandlerGuard() {
      if (installed) {
        qInstallMessageHandler(g_previous_qt_handler);
        g_previous_qt_handler = nullptr;
      }
    }
  } qt_handler_guard{otel_session.is_active()};

  auto startup_span = beatglass::telemetry::SpanScope(beatglass::telemetry::OperationId::desktop_startup);

  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("Beatglass"));
  QApplication::setOrganizationName(QStringLiteral("Beatglass"));
  QApplication::setDesktopFileName(QStringLiteral("org.beatglass.desktop"));
  app.setWindowIcon(beatglass::desktop::beatglass_app_icon());
  QQuickStyle::setStyle(QStringLiteral("Fusion"));
  const auto cli = beatglass::desktop::parse_desktop_cli(app.arguments());
  if (!cli.error.isEmpty()) {
    std::cerr << "error: " << cli.error.toStdString() << '\n'
              << beatglass::desktop::desktop_cli_usage(
                     app.arguments().isEmpty() ? QStringLiteral("beatglass-desktop") : app.arguments().first())
                     .toStdString();
    return 2;
  }
  if (cli.show_help) {
    std::cout << beatglass::desktop::desktop_cli_usage(
                     app.arguments().isEmpty() ? QStringLiteral("beatglass-desktop") : app.arguments().first())
                     .toStdString();
    return 0;
  }

#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  beatglass::desktop::ScreenshotCapturePlan screenshotPlan;
  bool needsOverlayForScreenshot = false;
  if (cli.has_screenshot_request()) {
    const auto env = beatglass::desktop::capture_runtime_environment();
    const auto schedule = beatglass::desktop::resolve_screenshot_schedule(cli, env);
    if (!schedule.ok) {
      std::cerr << "error: " << schedule.error.toStdString() << '\n';
      return 1;
    }
    needsOverlayForScreenshot = schedule.has_target(beatglass::desktop::ScreenshotTarget::Overlay);
    screenshotPlan.shots = std::move(schedule.shots);
  }
#endif

  Metadata metadata;
  AnalysisPresentation analysis;
  StorageRecoveryBridge storageRecovery;
  if (!cli.database_path.isEmpty()) {
    storageRecovery.setDatabasePath(cli.database_path);
  }
  if (!storageRecovery.databasePath().isEmpty()) storageRecovery.open();
  CaptureMonitorBridge captureMonitor;
  LibraryPreferences libraryPreferences;
  LivePresentation livePresentation;
  VisualizationPresentationBridge liveVisualization;
  VisualizationPresentationBridge trackVisualization;
  ThemePreferences themePreferences;
  LibraryCatalogBridge libraryCatalog;
  PlaybackSessionBridge playbackSession;
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
  beatglass::library_detail::JobExecutor analysisExecutor(2);
  AnalysisJobBridge analysisJob(analysisExecutor);
  analysisJob.setPresentationTargets(&analysis, &trackVisualization);
  const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  const QString cachePath = !cli.database_path.isEmpty()
      ? cli.database_path + QStringLiteral(".tracks.sqlite")
      : (cacheDir.isEmpty() ? QString{} : QDir(cacheDir).filePath(QStringLiteral("track-analysis-cache.sqlite")));
  if (!cachePath.isEmpty()) {
    analysisJob.setCacheDatabasePath(cachePath);
  }
#endif

  // Platform-specific audio capture, endpoint discovery, playback, and overlay
  // leaf drivers are selected at link time by CMake under src/desktop/platform/<os>/.
  beatglass::SourceEpochAllocator sourceEpochs;
  beatglass::desktop::EndpointBridge endpointSelection;
  beatglass::desktop::DjBridge djBridge(sourceEpochs);
  beatglass::desktop::OverlayController overlayController(
      beatglass::platform::make_overlay_native(), nullptr,
      std::make_unique<QSettings>(QSettings::NativeFormat, QSettings::UserScope,
                                  QStringLiteral("Beatglass"), QStringLiteral("Beatglass")));
  beatglass::desktop::TrayController trayController;

  QObject::connect(&endpointSelection, &beatglass::desktop::EndpointBridge::changed,
                   &djBridge, [&endpointSelection, &djBridge] {
                     const QString selected = endpointSelection.selectedEndpoint();
                     if (!selected.isEmpty()) djBridge.selectEndpoint(selected);
                   });
  QObject::connect(&captureMonitor, &CaptureMonitorBridge::startRequested,
                   &djBridge, &beatglass::desktop::DjBridge::start);
  QObject::connect(&captureMonitor, &CaptureMonitorBridge::stopRequested,
                   &djBridge, &beatglass::desktop::DjBridge::stop);
  QObject::connect(&djBridge, &beatglass::desktop::DjBridge::presentationUpdate,
                   &livePresentation, &LivePresentation::apply);
  std::uint64_t liveVisRevision = 0;
  QObject::connect(&djBridge, &beatglass::desktop::DjBridge::visualizationCleared,
                   &liveVisualization, [&liveVisualization, &liveVisRevision] {
                     liveVisualization.clear();
                     liveVisRevision = 0;
                   });
  QObject::connect(&djBridge, &beatglass::desktop::DjBridge::visualizationUpdate,
                   &liveVisualization, [&liveVisualization, &liveVisRevision](const beatglass::VisualizationFrame& frame) {
                     ++liveVisRevision;
                     liveVisualization.apply(liveVisualization.generation(), liveVisRevision, frame);
                   });
  QObject::connect(&djBridge, &beatglass::desktop::DjBridge::stateChanged,
                   &captureMonitor, [&captureMonitor, &djBridge] {
                     captureMonitor.syncStatus(djBridge.status());
                   });
  endpointSelection.refresh();

  QQmlApplicationEngine engine;
  engine.rootContext()->setContextProperty("endpointSelection", &endpointSelection);
  engine.rootContext()->setContextProperty("djBridge", &djBridge);
  engine.rootContext()->setContextProperty("metadata", &metadata);
  engine.rootContext()->setContextProperty("livePresentation", &livePresentation);
  engine.rootContext()->setContextProperty("captureMonitor", &captureMonitor);
  engine.rootContext()->setContextProperty("analysisPresentation", &analysis);
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
  engine.rootContext()->setContextProperty("analysisJob", &analysisJob);
#endif
  engine.rootContext()->setContextProperty("themePreferences", &themePreferences);
  engine.rootContext()->setContextProperty("visualizationPresentation", &liveVisualization);
  engine.rootContext()->setContextProperty("liveVisualizationPresentation", &liveVisualization);
  engine.rootContext()->setContextProperty("trackVisualizationPresentation", &trackVisualization);
  engine.rootContext()->setContextProperty("libraryCatalog", &libraryCatalog);
  engine.rootContext()->setContextProperty("libraryPreferences", &libraryPreferences);
  engine.rootContext()->setContextProperty("playbackSession", &playbackSession);
  engine.rootContext()->setContextProperty("storageRecovery", &storageRecovery);
  engine.rootContext()->setContextProperty("overlayController", &overlayController);
  engine.rootContext()->setContextProperty("trayController", &trayController);

  engine.load(QUrl("qrc:/Main.qml"));
  if (engine.rootObjects().isEmpty()) {
    startup_span.set_error("desktop.qml.load_failed", "Main.qml produced no root objects");
    return 1;
  }

  auto* mainWindow = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
  trayController.attach(mainWindow, &overlayController);

  bool screenshotMode = false;
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  screenshotMode = cli.has_screenshot_request();
#endif
  if (!screenshotMode) {
    trayController.showTrayIcon();
  }

  endpointSelection.startWatching();

#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  std::unique_ptr<beatglass::desktop::ScreenshotCaptureSession> screenshotSession;
  if (cli.has_screenshot_request()) {
    if (!mainWindow) {
      std::cerr << "error: main desktop window is unavailable for screenshot capture\n";
      return 1;
    }
    screenshotPlan.main_window = mainWindow;

    if (needsOverlayForScreenshot) {
      auto* overlayWindow = mainWindow->findChild<QQuickWindow*>(QStringLiteral("djOverlay"));
      if (!overlayWindow) {
        std::cerr << "error: overlay window is unavailable for screenshot capture\n";
        return 1;
      }
      screenshotPlan.overlay_window = overlayWindow;
      if (overlayController.available()) {
        overlayController.showOverlay();
      } else {
        overlayWindow->show();
      }
    }

    screenshotSession = std::make_unique<beatglass::desktop::ScreenshotCaptureSession>(std::move(screenshotPlan));
    QObject::connect(screenshotSession.get(), &beatglass::desktop::ScreenshotCaptureSession::shotCaptured, &app,
                     [](const QString& path) {
                       std::cout << path.toStdString() << '\n';
                       std::cout.flush();
                     });
    QObject::connect(screenshotSession.get(), &beatglass::desktop::ScreenshotCaptureSession::finished, &app,
                     [&app, &overlayController, needsOverlayForScreenshot](
                         bool ok, const QStringList&, const QString& error) {
                       if (needsOverlayForScreenshot) overlayController.hideOverlay();
                       if (!ok) {
                         std::cerr << "error: " << error.toStdString() << '\n';
                         app.exit(1);
                         return;
                       }
                       app.exit(0);
                     });
    screenshotSession->start();
  }
#endif

  startup_span.end();
  QTimer watchdog_timer;
  watchdog_timer.setInterval(250);
  QObject::connect(&watchdog_timer, &QTimer::timeout, &app, [&watchdog_state] { watchdog_state.pulse(); });
  watchdog_state.pulse();
  watchdog_state.armed.store(true, std::memory_order_release);
  watchdog_timer.start();
  const int exit_code = app.exec();
  watchdog_state.armed.store(false, std::memory_order_release);
  watchdog_timer.stop();
  return exit_code;
}
