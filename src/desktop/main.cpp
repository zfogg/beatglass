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
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
#include "beatglass/core/file_analysis.hpp"
#include "beatglass/core/musical_intelligence.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#endif
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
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
    endpointSelection.startWatching();
  }

#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  std::unique_ptr<beatglass::desktop::ScreenshotCaptureSession> screenshotSession;
  if (cli.has_screenshot_request()) {
    if (!mainWindow) {
      std::cerr << "error: main desktop window is unavailable for screenshot capture\n";
      return 1;
    }

    // Optional Debug-only visual inspection hooks driven by real analyzed audio files.
    const QString winSizeEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_SIZE");
    if (!winSizeEnv.isEmpty()) {
      const auto parts = winSizeEnv.split('x');
      if (parts.size() == 2) {
        const int w = parts[0].toInt();
        const int h = parts[1].toInt();
        if (w >= 480 && h >= 420) {
          mainWindow->resize(w, h);
        }
      }
    }

    const QString folderEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_FOLDER");
    if (!folderEnv.isEmpty()) {
      const QString absFolder = QFileInfo(folderEnv).absoluteFilePath();
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
      // Populate the real SQLite cache for audio files in the screenshot folder if not yet cached.
      const QDir dir(absFolder);
      const QStringList audioFiles = dir.entryList(
          {QStringLiteral("*.wav"), QStringLiteral("*.flac"), QStringLiteral("*.mp3"),
           QStringLiteral("*.aiff"), QStringLiteral("*.aif")},
          QDir::Files, QDir::Name);
      for (const QString& fileName : audioFiles) {
        const QString absFile = dir.filePath(fileName);
        const QVariantMap existing = analysisJob.cachedTrackSummary(absFile);
        if (!existing.value(QStringLiteral("cached")).toBool() ||
            !existing.value(QStringLiteral("fresh")).toBool()) {
          try {
            const auto analyzed = beatglass::analyze_music_file(absFile.toStdString());
            const auto payload = QString::fromStdString(beatglass::serialize_track_analysis_json(analyzed));
            analysisJob.cacheTrackPayload(absFile, payload);
          } catch (...) {}
        }
      }
#endif
      const QUrl folderUrl = QUrl::fromLocalFile(absFolder);
      mainWindow->setProperty("browseFolder", folderUrl);
    }

    const QString trackEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_TRACK");
    if (!trackEnv.isEmpty() && QFileInfo::exists(trackEnv)) {
      try {
        const auto absTrack = QFileInfo(trackEnv).absoluteFilePath();
        const auto track = beatglass::analyze_music_file(absTrack.toStdString());
        const auto json = QString::fromStdString(beatglass::serialize_track_analysis_json(track));
        analysis.publishTrackAnalysis(track);
        beatglass::VisualizationFrame vf{};
        vf.epoch = 1;
        vf.first_frame = 0;
        vf.end_frame = std::max<std::uint64_t>(1, track.total_frames);
        vf.sample_rate = track.sample_rate > 0 ? track.sample_rate : 44100;
        for (unsigned i = 0; i < beatglass::VisualizationFrame::waveform_size && !track.waveform.empty(); ++i) {
          const std::size_t idx = std::min<std::size_t>(
              track.waveform.size() - 1,
              (static_cast<std::size_t>(i) * track.waveform.size()) / beatglass::VisualizationFrame::waveform_size);
          vf.minimum[i] = std::clamp(track.waveform[idx].minimum, -1.0f, 1.0f);
          vf.maximum[i] = std::clamp(track.waveform[idx].maximum, -1.0f, 1.0f);
        }
        for (std::size_t k = 0; k < std::min<std::size_t>(track.spectrum.size(), beatglass::VisualizationFrame::spectrum_size); ++k) {
          vf.magnitude[k] = track.spectrum[k];
        }
        trackVisualization.clear();
        trackVisualization.apply(trackVisualization.generation(), 1, vf);
        mainWindow->setProperty("selectedName", QFileInfo(absTrack).fileName());
        mainWindow->setProperty("selectedAudioUrl", QUrl::fromLocalFile(absTrack));
        mainWindow->setProperty("metadataStatus",
            QStringLiteral("%1 | %2 Hz | %3 channels | %4 seconds")
                .arg(QString::fromStdString(track.format))
                .arg(track.sample_rate)
                .arg(track.channels)
                .arg(track.duration_seconds, 0, 'f', 2));
        mainWindow->setProperty("trackDetailOpen", true);
        if (track.total_frames > 0) {
          playbackSession.openSource(QUrl::fromLocalFile(absTrack), 1);
          const qulonglong playFrame = track.total_frames / 3;
          playbackSession.seek(playFrame, 2);
        }
        (void)json;
      } catch (...) {}
    }

    const QString pageEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_PAGE").toLower();
    if (pageEnv == QStringLiteral("dj")) {
      if (auto* nav = mainWindow->findChild<QObject*>(QStringLiteral("navigation"))) {
        nav->setProperty("currentIndex", 1);
      }
    } else if (pageEnv == QStringLiteral("settings")) {
      if (auto* nav = mainWindow->findChild<QObject*>(QStringLiteral("navigation"))) {
        nav->setProperty("currentIndex", 2);
      }
    }

    screenshotPlan.main_window = mainWindow;

    if (needsOverlayForScreenshot) {
      auto* overlayWindow = mainWindow->findChild<QQuickWindow*>(QStringLiteral("djOverlay"));
      if (!overlayWindow) {
        std::cerr << "error: overlay window is unavailable for screenshot capture\n";
        return 1;
      }
      const QString ovSizeEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_OVERLAY_SIZE");
      if (!ovSizeEnv.isEmpty()) {
        const auto parts = ovSizeEnv.split('x');
        if (parts.size() == 2) {
          const int w = parts[0].toInt();
          const int h = parts[1].toInt();
          if (w >= 260 && h >= 170) overlayWindow->resize(w, h);
        }
      }
      screenshotPlan.overlay_window = overlayWindow;
      if (overlayController.available()) {
        overlayController.showOverlay();
      } else {
        overlayWindow->show();
      }
    }

    // Apply live-file snapshot & visualization AFTER overlay show/geometry sync
    // so initial geometry announcement does not clear the live frame or mark it stale.
    const QString liveEnv = qEnvironmentVariable("BEATGLASS_SCREENSHOT_LIVE_FILE");
    if (!liveEnv.isEmpty() && QFileInfo::exists(liveEnv)) {
      try {
        const auto absLive = QFileInfo(liveEnv).absoluteFilePath();
        const auto track = beatglass::analyze_music_file(absLive.toStdString());
        auto snap = std::make_shared<beatglass::Snapshot>();
        snap->state = beatglass::TrackingState::tracking;
        snap->observed_through = {1, track.total_frames};
        snap->sample_rate = track.sample_rate;
        snap->bpm = track.bpm;
        snap->beat_phase = 0.25f;
        snap->signal_level = 0.74f;
        snap->tempo_uncertainty = beatglass::uncertainty_label(track.tempo_uncertainty);
        snap->harmony_uncertainty = beatglass::uncertainty_label(track.track_key.uncertainty);
        if (track.track_key.key) {
          snap->key_candidates.push_back({track.track_key.key->label, track.track_key.strength});
          snap->camelot_key = track.track_key.key->camelot;
        }
        if (track.track_key.alternative) {
          snap->alternative_key = track.track_key.alternative->label;
          snap->alternative_camelot = track.track_key.alternative->camelot;
        }
        snap->chords = track.chords;
        mainWindow->setProperty("lastSelectedEndpointId", endpointSelection.selectedEndpoint());
        captureMonitor.syncStatus(QStringLiteral("Monitoring"));
        livePresentation.apply({1, snap});
        mainWindow->setProperty("overlayDisplayRecoveryPending", false);
        mainWindow->setProperty("overlayCaptureEvidenceStale", false);

        beatglass::VisualizationFrame vf{};
        vf.epoch = 1;
        vf.first_frame = 0;
        vf.end_frame = std::max<std::uint64_t>(1, track.total_frames);
        vf.sample_rate = track.sample_rate > 0 ? track.sample_rate : 44100;
        for (unsigned i = 0; i < beatglass::VisualizationFrame::waveform_size && !track.waveform.empty(); ++i) {
          const std::size_t idx = std::min<std::size_t>(
              track.waveform.size() - 1,
              (static_cast<std::size_t>(i) * track.waveform.size()) / beatglass::VisualizationFrame::waveform_size);
          vf.minimum[i] = std::clamp(track.waveform[idx].minimum, -1.0f, 1.0f);
          vf.maximum[i] = std::clamp(track.waveform[idx].maximum, -1.0f, 1.0f);
        }
        for (std::size_t k = 0; k < std::min<std::size_t>(track.spectrum.size(), beatglass::VisualizationFrame::spectrum_size); ++k) {
          vf.magnitude[k] = track.spectrum[k];
        }
        liveVisualization.clear();
        ++liveVisRevision;
        liveVisualization.apply(liveVisualization.generation(), liveVisRevision, vf);
      } catch (...) {}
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
