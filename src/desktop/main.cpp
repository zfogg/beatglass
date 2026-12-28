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
#include "storage_recovery_bridge.hpp"
#include "theme_preferences.hpp"
#include "visualization_presentation_bridge.hpp"
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
#include "analysis_job_bridge.hpp"
#include "beatglass/library/detail/job_executor.hpp"
#endif
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include <memory>

int main(int argc, char** argv) {
  QGuiApplication app(argc, argv);
  Metadata metadata;
  AnalysisPresentation analysis;
  StorageRecoveryBridge storageRecovery;
  const QStringList args = app.arguments();
  const int storageIndex = args.indexOf(QStringLiteral("--database"));
  if (storageIndex >= 0 && storageIndex + 1 < args.size()) {
    storageRecovery.setDatabasePath(args.at(storageIndex + 1));
  }
  if (!storageRecovery.databasePath().isEmpty()) storageRecovery.open();
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
  beatglass::library_detail::JobExecutor analysisExecutor(2);
  AnalysisJobBridge analysisJob(analysisExecutor);
#endif
  CaptureMonitorBridge captureMonitor;
  LibraryPreferences libraryPreferences;
  LivePresentation livePresentation;
  VisualizationPresentationBridge visualization;
  ThemePreferences themePreferences;
  LibraryCatalogBridge libraryCatalog;
  PlaybackSessionBridge playbackSession;

  // Platform-specific audio capture, endpoint discovery, playback, and overlay
  // leaf drivers are selected at link time by CMake under src/desktop/platform/<os>/.
  beatglass::SourceEpochAllocator sourceEpochs;
  beatglass::desktop::EndpointBridge endpointSelection;
  beatglass::desktop::DjBridge djBridge(sourceEpochs);
  beatglass::desktop::OverlayController overlayController(
      beatglass::platform::make_overlay_native(), nullptr,
      std::make_unique<QSettings>(QSettings::NativeFormat, QSettings::UserScope,
                                  QStringLiteral("Beatglass"), QStringLiteral("Beatglass")));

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
  QObject::connect(&djBridge, &beatglass::desktop::DjBridge::stateChanged,
                   &captureMonitor, [&captureMonitor, &djBridge] {
                     captureMonitor.syncStatus(djBridge.status());
                   });
  endpointSelection.refresh();
  endpointSelection.startWatching();

  QQmlApplicationEngine engine;
  engine.rootContext()->setContextProperty("endpointSelection", &endpointSelection);
  engine.rootContext()->setContextProperty("metadata", &metadata);
  engine.rootContext()->setContextProperty("livePresentation", &livePresentation);
  engine.rootContext()->setContextProperty("captureMonitor", &captureMonitor);
  engine.rootContext()->setContextProperty("analysisPresentation", &analysis);
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
  engine.rootContext()->setContextProperty("analysisJob", &analysisJob);
#endif
  engine.rootContext()->setContextProperty("themePreferences", &themePreferences);
  engine.rootContext()->setContextProperty("visualizationPresentation", &visualization);
  engine.rootContext()->setContextProperty("libraryCatalog", &libraryCatalog);
  engine.rootContext()->setContextProperty("libraryPreferences", &libraryPreferences);
  engine.rootContext()->setContextProperty("playbackSession", &playbackSession);
  engine.rootContext()->setContextProperty("storageRecovery", &storageRecovery);
  engine.rootContext()->setContextProperty("overlayController", &overlayController);

  engine.load(QUrl("qrc:/Main.qml"));
  if (engine.rootObjects().isEmpty()) return 1;
  return app.exec();
}
