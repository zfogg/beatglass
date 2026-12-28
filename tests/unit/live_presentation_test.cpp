#include "analysis_presentation.hpp"
#include "beatglass/core/harmony.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#include "live_presentation.hpp"
#include "visualization_presentation_bridge.hpp"
#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
#include "analysis_job_bridge.hpp"
#include "beatglass/library/detail/job_executor.hpp"
#endif
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

class LivePresentationTest : public QObject {
  Q_OBJECT
private slots:
  void clearRejectsDelayedValues() {
    LivePresentation model;
    QSignalSpy spy(&model, &LivePresentation::changed);
    auto snapshot = std::make_shared<beatglass::Snapshot>();
    snapshot->state = beatglass::TrackingState::tracking;
    snapshot->bpm = 123.4f;
    snapshot->key_candidates.push_back({"C major", 0.4f});
    snapshot->observed_through = {1, 2};
    snapshot->chords.push_back({{1, 0}, {1, 1}, {"Am", 0.5f}});
    QVERIFY(model.apply({1, snapshot}));
    QCOMPARE(model.status(), QString("Tracking"));
    QCOMPARE(model.tempo(), QString("123.4"));
    QCOMPARE(model.key(), QString("C major"));
    QCOMPARE(model.chord(), QString("Am"));
    auto silent = std::make_shared<beatglass::Snapshot>(*snapshot);
    silent->state = beatglass::TrackingState::silent;
    QVERIFY(model.apply({2, silent}));
    QCOMPARE(model.tempo(), QStringLiteral("\u2014"));
    QVERIFY(model.apply({3, {}}));
    QVERIFY(!model.apply({2, snapshot}));
    QCOMPARE(spy.count(), 3);
    QCOMPARE(model.status(), QString("Stopped"));
    QCOMPARE(model.tempo(), QStringLiteral("\u2014"));
    QCOMPARE(model.key(), QStringLiteral("\u2014"));
    QCOMPARE(model.chord(), QStringLiteral("\u2014"));
  }

  void missingValuesRemainUnknown() {
    LivePresentation model;
    auto snapshot = std::make_shared<beatglass::Snapshot>();
    snapshot->state = beatglass::TrackingState::acquiring;
    snapshot->bpm = -1;
    QVERIFY(model.apply({0, snapshot}));
    QCOMPARE(model.status(), QString("Acquiring"));
    QCOMPARE(model.tempo(), QStringLiteral("\u2014"));
  }

  void liveHarmonyCamelotPhaseAndUncertainty() {
    LivePresentation model;
    auto snapshot = std::make_shared<beatglass::Snapshot>();
    snapshot->state = beatglass::TrackingState::tracking;
    snapshot->sample_rate = 44100;
    snapshot->observed_through = {1, 441000};
    snapshot->bpm = 124.0f;
    snapshot->beat_phase = 0.5f;
    snapshot->signal_level = 0.8f;
    snapshot->tempo_uncertainty = "confident";
    snapshot->harmony_uncertainty = "provisional";
    snapshot->key_candidates.push_back({"A minor", 0.82f});
    snapshot->camelot_key = "8A";
    snapshot->alternative_key = "C major";
    snapshot->alternative_camelot = "8B";
    snapshot->chords.push_back({{1, 0}, {1, 88200}, {"Am", 0.9f}});
    snapshot->chords.push_back({{1, 88200}, {1, 176400}, {"F", 0.88f}});
    snapshot->chords.push_back({{1, 176400}, {1, 264600}, {"C", 0.86f}});

    QVERIFY(model.apply({1, snapshot}));
    QCOMPARE(model.shortKey(), QStringLiteral("Am"));
    QCOMPARE(model.camelot(), QStringLiteral("8A"));
    QCOMPARE(model.alternativeKey(), QStringLiteral("C major"));
    QCOMPARE(model.alternativeCamelot(), QStringLiteral("8B"));
    QCOMPARE(model.chord(), QStringLiteral("C"));
    QCOMPARE(model.recentChords().size(), 3);
    QCOMPARE(model.harmonyUncertainty(), QStringLiteral("provisional"));
    QCOMPARE(model.tempoUncertainty(), QStringLiteral("confident"));
    QVERIFY(qAbs(model.beatPhase() - 0.5) < 0.01);
    QVERIFY(qAbs(model.signalLevel() - 0.8) < 0.01);

    QVERIFY(model.apply({2, {}}));
    QCOMPARE(model.camelot(), QString());
    QCOMPARE(model.recentChords().size(), 0);
    QCOMPARE(model.harmonyUncertainty(), QStringLiteral("unknown"));
  }

  void analysisPresentationPublishesTrackAnalysisAndChordLookup() {
    beatglass::TrackAnalysisResult track;
    track.format = "WAV";
    track.sample_rate = 44100;
    track.channels = 2;
    track.total_frames = 441000;
    track.duration_seconds = 10.0;
    track.bpm = 124.0f;
    track.tempo_uncertainty = beatglass::UncertaintyLevel::confident;
    track.track_key.key = beatglass::make_musical_key(9, beatglass::MusicalMode::minor);
    track.track_key.alternative = beatglass::make_musical_key(0, beatglass::MusicalMode::major);
    track.track_key.uncertainty = beatglass::UncertaintyLevel::provisional;
    track.beat_frames = {0, 21339, 42677, 64016};
    track.chords = {
        {{1, 0}, {1, 176400}, {"Am", 0.92f}},
        {{1, 176400}, {1, 352800}, {"F", 0.89f}},
        {{1, 352800}, {1, 441000}, {"G", 0.91f}},
    };
    track.waveform = {{-0.5f, 0.5f}, {-0.8f, 0.8f}, {-0.3f, 0.4f}};
    track.spectrum = {0.1f, 0.4f, 0.2f};

    AnalysisPresentation pres;
    pres.publishTrackAnalysis(track);
    QVERIFY(pres.hasResult());
    QCOMPARE(pres.bpm(), QStringLiteral("124.0"));
    QCOMPARE(pres.key(), QStringLiteral("A minor"));
    QCOMPARE(pres.shortKey(), QStringLiteral("Am"));
    QCOMPARE(pres.camelot(), QStringLiteral("8A"));
    QCOMPARE(pres.alternativeKey(), QStringLiteral("C major"));
    QCOMPARE(pres.alternativeCamelot(), QStringLiteral("8B"));
    QCOMPARE(pres.beatCount(), 4);
    QCOMPARE(pres.chords().size(), 3);
    QCOMPARE(pres.waveform().size(), 3);
    QCOMPARE(pres.chordIndexAtFrame(10000), 0);
    QCOMPARE(pres.chordLabelAtFrame(10000), QStringLiteral("Am"));
    QCOMPARE(pres.chordIndexAtFrame(200000), 1);
    QCOMPARE(pres.chordLabelAtFrame(200000), QStringLiteral("F"));
    QCOMPARE(pres.chordIndexAtFrame(400000), 2);
    QCOMPARE(pres.chordLabelAtFrame(400000), QStringLiteral("G"));

    // Verify JSON round-trip publication matches.
    const QString json = QString::fromStdString(beatglass::serialize_track_analysis_json(track));
    AnalysisPresentation fromJson;
    QVERIFY(fromJson.publishJson(json));
    QCOMPARE(fromJson.camelot(), QStringLiteral("8A"));
    QCOMPARE(fromJson.chordLabelAtFrame(200000), QStringLiteral("F"));

    fromJson.clear();
    QVERIFY(!fromJson.hasResult());
    QCOMPARE(fromJson.chords().size(), 0);
  }

  void visualizationPresentationBridgeConstructsTwoElementWaveformPairs() {
    VisualizationPresentationBridge bridge;
    beatglass::VisualizationFrame frame{};
    frame.epoch = 1;
    frame.first_frame = 0;
    frame.end_frame = 1024;
    frame.sample_rate = 44100;
    for (unsigned i = 0; i < beatglass::VisualizationFrame::waveform_size; ++i) {
      frame.minimum[i] = -0.65f;
      frame.maximum[i] = 0.72f;
    }
    frame.magnitude[1] = 0.5f;

    QVERIFY(bridge.apply(bridge.generation(), 1, frame));
    const QVariantList wf = bridge.waveform();
    QCOMPARE(wf.size(), static_cast<qsizetype>(beatglass::VisualizationFrame::waveform_size));
    const QVariantList firstPair = wf.first().toList();
    QCOMPARE(firstPair.size(), 2);
    QVERIFY(qAbs(firstPair.at(0).toDouble() - (-0.65)) < 1e-4);
    QVERIFY(qAbs(firstPair.at(1).toDouble() - 0.72) < 1e-4);
  }

#ifdef BEATGLASS_BUILD_DESKTOP_ANALYSIS
  void analysisJobBridgeCachesAndReopensTrackFromSqlite() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString audioPath = dir.filePath(QStringLiteral("night-drive.wav"));
    {
      QFile f(audioPath);
      QVERIFY(f.open(QIODevice::WriteOnly));
      f.write("RIFF-placeholder-bytes");
    }

    beatglass::TrackAnalysisResult track;
    track.format = "WAV";
    track.sample_rate = 44100;
    track.channels = 2;
    track.total_frames = 441000;
    track.duration_seconds = 10.0;
    track.bpm = 124.0f;
    track.tempo_uncertainty = beatglass::UncertaintyLevel::confident;
    track.track_key.key = beatglass::make_musical_key(9, beatglass::MusicalMode::minor);
    track.track_key.uncertainty = beatglass::UncertaintyLevel::provisional;
    track.beat_frames = {0, 21339};
    track.chords = {{{1, 0}, {1, 441000}, {"Am", 0.9f}}};
    track.waveform = {{-0.5f, 0.5f}, {-0.6f, 0.6f}};
    track.spectrum = {0.1f, 0.3f};
    const QString payload = QString::fromStdString(beatglass::serialize_track_analysis_json(track));

    beatglass::library_detail::JobExecutor executor(1);
    AnalysisJobBridge bridge(executor);
    AnalysisPresentation analysis;
    VisualizationPresentationBridge vis;
    bridge.setPresentationTargets(&analysis, &vis);
    QVERIFY(bridge.setCacheDatabasePath(dir.filePath(QStringLiteral("tracks.sqlite"))));
    QVERIFY(bridge.cacheTrackPayload(audioPath, payload));
    QCOMPARE(bridge.cachedTrackCount(), 1);

    const QVariantMap summary = bridge.cachedTrackSummary(audioPath);
    QVERIFY(summary.value(QStringLiteral("found")).toBool());
    QCOMPARE(summary.value(QStringLiteral("camelot")).toString(), QStringLiteral("8A"));
    QCOMPARE(summary.value(QStringLiteral("shortKey")).toString(), QStringLiteral("Am"));
    QVERIFY(qAbs(summary.value(QStringLiteral("bpm")).toDouble() - 124.0) < 0.01);

    // Fast reopen from cache hydrates both AnalysisPresentation and VisualizationPresentationBridge.
    QVERIFY(bridge.loadCachedTrack(audioPath));
    QVERIFY(analysis.hasResult());
    QCOMPARE(analysis.camelot(), QStringLiteral("8A"));
    QCOMPARE(vis.waveform().size(), static_cast<qsizetype>(beatglass::VisualizationFrame::waveform_size));

    // Camelot sort ordering is deterministic (1A < 8A < 8B < unknown).
    QVERIFY(bridge.camelotSortIndex(QStringLiteral("1A")) < bridge.camelotSortIndex(QStringLiteral("8A")));
    QVERIFY(bridge.camelotSortIndex(QStringLiteral("8A")) < bridge.camelotSortIndex(QStringLiteral("8B")));
    QVERIFY(bridge.camelotSortIndex(QStringLiteral("8B")) < bridge.camelotSortIndex(QStringLiteral("Unknown")));

    // Modifying the file invalidates cached summary as stale.
    {
      QFile f(audioPath);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Append));
      f.write("-modified-length");
    }
    const QVariantMap staleSummary = bridge.cachedTrackSummary(audioPath);
    QVERIFY(!staleSummary.value(QStringLiteral("found")).toBool());
    QVERIFY(staleSummary.value(QStringLiteral("stale")).toBool());
  }
#endif
};

QTEST_GUILESS_MAIN(LivePresentationTest)
#include "live_presentation_test.moc"
