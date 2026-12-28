#pragma once
#include "beatglass/library/analysis_runner.hpp"
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QVariantMap>
#include <memory>
#include <vector>

class AnalysisPresentation;
class VisualizationPresentationBridge;
namespace beatglass { struct TrackAnalysisResult; }

/** GUI-thread bridge for source-attributed analysis jobs with fast SQLite track-result caching.
 * Operations are retained for explicit retry; cancellation is cooperative.
 * Completed TrackAnalysisResult JSON payloads are persisted to the local SQLite cache
 * and published directly into AnalysisPresentation and VisualizationPresentationBridge.
 */
class AnalysisJobBridge final : public QObject {
  Q_OBJECT
  Q_PROPERTY(qulonglong frames READ frames NOTIFY progressChanged)
  Q_PROPERTY(qulonglong totalFrames READ totalFrames NOTIFY progressChanged)
  Q_PROPERTY(bool progressKnown READ progressKnown NOTIFY progressChanged)
  Q_PROPERTY(double progressFraction READ progressFraction NOTIFY progressChanged)
  Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  Q_PROPERTY(QString result READ result NOTIFY resultChanged)
  Q_PROPERTY(QString sourcePath READ sourcePath NOTIFY sourceChanged)
  Q_PROPERTY(QString failureReason READ failureReason NOTIFY failureChanged)
  Q_PROPERTY(QString recoveryStatus READ recoveryStatus NOTIFY statusChanged)
  Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY provenanceChanged)
  Q_PROPERTY(QString configurationId READ configurationId NOTIFY provenanceChanged)
  Q_PROPERTY(QString analysisMode READ analysisMode NOTIFY provenanceChanged)
  Q_PROPERTY(bool canCancel READ canCancel NOTIFY statusChanged)
  Q_PROPERTY(bool canRetry READ canRetry NOTIFY statusChanged)
  Q_PROPERTY(int batchAcceptedCount READ batchAcceptedCount NOTIFY batchChanged)
  Q_PROPERTY(int batchRejectedCount READ batchRejectedCount NOTIFY batchChanged)
  Q_PROPERTY(int batchCapacity READ batchCapacity CONSTANT)
  Q_PROPERTY(int batchResultsPublished READ batchResultsPublished NOTIFY batchChanged)
  Q_PROPERTY(QString batchLastResult READ batchLastResult NOTIFY batchChanged)
  Q_PROPERTY(QString batchLastSource READ batchLastSource NOTIFY batchChanged)
  Q_PROPERTY(int batchFailedCount READ batchFailedCount NOTIFY batchChanged)
  Q_PROPERTY(int batchCancelledCount READ batchCancelledCount NOTIFY batchChanged)
  Q_PROPERTY(int batchCompletedCount READ batchCompletedCount NOTIFY batchChanged)
  Q_PROPERTY(int batchQueuedCount READ batchQueuedCount NOTIFY batchChanged)
  Q_PROPERTY(qulonglong batchTotalFrames READ batchTotalFrames NOTIFY batchChanged)
  Q_PROPERTY(bool batchProgressKnown READ batchProgressKnown NOTIFY batchChanged)
  Q_PROPERTY(double batchProgressFraction READ batchProgressFraction NOTIFY batchChanged)
  Q_PROPERTY(int cachedTrackCount READ cachedTrackCount NOTIFY cacheChanged)
public:
  explicit AnalysisJobBridge(beatglass::library_detail::JobExecutor&, QObject* parent = nullptr);
  ~AnalysisJobBridge() override;

  /** Attach optional GUI presentation targets updated when analysis completes or loads from cache. */
  void setPresentationTargets(AnalysisPresentation* analysis,
                              VisualizationPresentationBridge* visualization) noexcept;

  /** Configure and open the local SQLite track-analysis cache file for fast reopen. */
  bool setCacheDatabasePath(const QString& path);

  std::shared_ptr<beatglass::library::RetryableAnalysis> submit(beatglass::library::AnalysisOperation);
  qulonglong frames() const noexcept { return frames_; }
  qulonglong totalFrames() const noexcept { return total_frames_; }
  bool progressKnown() const noexcept { return progress_known_; }
  double progressFraction() const noexcept {
    if (!progress_known_) return -1.0;
    if (total_frames_ == 0) return 1.0;
    return static_cast<double>(frames_) / static_cast<double>(total_frames_);
  }
  QString status() const { return status_; }
  QString result() const { return result_; }
  QString sourcePath() const { return sourcePath_; }
  QString failureReason() const { return failureReason_; }
  QString recoveryStatus() const { return recoveryStatus_; }
  QString engineVersion() const { return engineVersion_; }
  QString configurationId() const { return configurationId_; }
  QString analysisMode() const { return analysisMode_; }
  bool canCancel() const noexcept;
  bool canRetry() const noexcept;
  int cachedTrackCount() const noexcept;

  /** Cancel the active job, publish Cancelled immediately, and clear stale result presentation. */
  Q_INVOKABLE void cancel();
  Q_INVOKABLE void retry();
  /** Discard the terminal single-job recovery state without touching source files. */
  Q_INVOKABLE void discard();
  /** Submit a path-backed decoder/musical-intelligence operation on the worker queue. */
  Q_INVOKABLE bool submitFile(const QString& path, const QString& contentHash,
                              const QString& engineVersion, const QString& configurationId,
                              const QString& mode = QStringLiteral("offline"));
  /** Fingerprint and queue one selected local file, reusing fresh cache when available. */
  Q_INVOKABLE bool submitSelectedFile(const QString& path);
  /** Force a fresh musical intelligence analysis for path, bypassing any cached entry. */
  Q_INVOKABLE bool reanalyzeSelectedFile(const QString& path);
  /** Fast O(1) stat + SQLite lookup of cached BPM, key, Camelot, duration, and freshness for one library row (never hashes file bytes). */
  Q_INVOKABLE QVariantMap cachedTrackSummary(const QString& path) const;
  /** Validate persisted SHA-256 content identity for path and hydrate AnalysisPresentation and VisualizationPresentationBridge from cache. */
  Q_INVOKABLE bool loadCachedTrack(const QString& path);
  /** Persist a real serialized TrackAnalysisResult JSON payload and SHA-256 content identity into the SQLite track cache. */
  bool cacheTrackPayload(const QString& path, const QString& rawPayload);
  /** Number of selected-track content-hash validations performed by cache reopen calls (diagnostic for tests). */
  std::uint64_t cacheContentHashChecks() const noexcept;
  /** Return deterministic Camelot wheel sort index (1..24, or 999 for unknown) for Library sorting. */
  Q_INVOKABLE int camelotSortIndex(const QString& keyOrCamelot) const;
  /** Fingerprint and queue a bounded batch of selected local files. */
  Q_INVOKABLE int submitSelectedFiles(const QStringList& paths);
  /** Submit a bounded batch, publish Queued/Failed aggregate state, and retain accepted operations for retry. */
  int submitBatch(std::vector<beatglass::library::AnalysisOperation> operations, int priority = 0);
  /** Cancel active batch jobs, publish Cancelled immediately, and clear stale result/batch presentation. */
  Q_INVOKABLE void cancelBatch();
  /** Retry terminal batch jobs and immediately publish the refreshed aggregate state. */
  Q_INVOKABLE bool retryBatch();
  /** Discard terminal batch recovery state without touching source files. */
  Q_INVOKABLE void discardBatch();

  int batchAcceptedCount() const noexcept { return batchAccepted_; }
  int batchRejectedCount() const noexcept { return batchRejected_; }
  int batchCapacity() const noexcept { return batchCapacity_; }
  int batchResultsPublished() const noexcept { return batchResultsPublished_; }
  QString batchLastResult() const { return batchLastResult_; }
  QString batchLastSource() const { return batchLastSource_; }
  int batchFailedCount() const noexcept { return batchFailedCount_; }
  int batchCancelledCount() const noexcept { return batchCancelledCount_; }
  int batchCompletedCount() const noexcept { return batchCompletedCount_; }
  int batchQueuedCount() const noexcept { return batchAccepted_ - batchCompletedCount_ - batchFailedCount_ - batchCancelledCount_; }
  qulonglong batchTotalFrames() const noexcept { return batch_total_frames_; }
  bool batchProgressKnown() const noexcept { return batch_progress_known_; }
  double batchProgressFraction() const noexcept {
    if (!batch_progress_known_) return -1.0;
    if (batch_total_frames_ == 0) return 1.0;
    return static_cast<double>(frames_) / static_cast<double>(batch_total_frames_);
  }

signals:
  void progressChanged();
  void statusChanged();
  void resultChanged();
  void sourceChanged();
  void failureChanged();
  void provenanceChanged();
  void batchChanged();
  void cacheChanged();
  void trackCacheUpdated(const QString& path);

private slots:
  void poll();

private:
  struct TrackCacheStore;
  struct SubmittedRequest;
  void setStatus();
  bool loadCachedTrackInternal(const QString& path, std::string* computedDigest);
  void handleCompletedRequest(const SubmittedRequest& req, const QString& rawPayload,
                              const QString& displayedText, bool fileUnchanged);
  void publishTrackToPresentation(const beatglass::TrackAnalysisResult& track);

  beatglass::library::AnalysisRunner runner_;
  std::unique_ptr<TrackCacheStore> cache_store_;
  QPointer<AnalysisPresentation> analysis_presentation_;
  QPointer<VisualizationPresentationBridge> visualization_bridge_;
  std::uint64_t vis_revision_{0};
  std::uint64_t active_generation_{0};
  std::shared_ptr<beatglass::library::RetryableAnalysis> retryable_;
  std::vector<std::shared_ptr<beatglass::library::RetryableAnalysis>> batch_;
  int batchAccepted_{};
  int batchRejected_{};
  int batchResultsPublished_{};
  QString batchLastResult_;
  QString batchLastSource_;
  int batchFailedCount_{};
  int batchCancelledCount_{};
  int batchCompletedCount_{};
  qulonglong batch_total_frames_{};
  bool batch_progress_known_{};
  const int batchCapacity_{8};
  QTimer poll_timer_;
  QPointer<AnalysisJobBridge> weak_self_{this};
  qulonglong frames_{};
  qulonglong total_frames_{};
  bool progress_known_{};
  QString status_{QStringLiteral("Idle")};
  QString result_;
  QString sourcePath_;
  QString failureReason_;
  QString recoveryStatus_;
  QString engineVersion_;
  QString configurationId_;
  QString analysisMode_;
};
