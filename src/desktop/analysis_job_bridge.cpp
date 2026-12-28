#include "analysis_job_bridge.hpp"
#include "analysis_presentation.hpp"
#include "visualization_presentation_bridge.hpp"
#include "beatglass/core/harmony.hpp"
#include "beatglass/core/track_analysis_codec.hpp"
#include "beatglass/library/detail/file_fingerprint.hpp"
#include "beatglass/library/file_analysis_operation.hpp"
#include <QDir>
#include <QFileInfo>
#include <sqlite3.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <mutex>

namespace {
constexpr std::size_t kMaxDisplayedResultBytes = 4096;
constexpr const char* kDefaultEngineVersion = "beatglass-musical-intelligence-v2";
constexpr const char* kDefaultConfigId = "shared-kfr-hpcp-viterbi-v2";

bool addBatchTotal(qulonglong& total, qulonglong value) noexcept {
  if (value > std::numeric_limits<qulonglong>::max() - total) {
    total = 0;
    return false;
  }
  total += value;
  return true;
}

std::string displayedResult(std::string value) {
  if (value.size() <= kMaxDisplayedResultBytes) return value;
  value.resize(kMaxDisplayedResultBytes);
  value += "\xe2\x80\xa6[truncated]";
  return value;
}

QString stateText(beatglass::library_detail::TrackedState state) {
  using beatglass::library_detail::TrackedState;
  switch (state) {
    case TrackedState::queued: return QStringLiteral("Queued");
    case TrackedState::running: return QStringLiteral("Running");
    case TrackedState::completed: return QStringLiteral("Complete");
    case TrackedState::cancelled: return QStringLiteral("Cancelled");
    case TrackedState::failed: return QStringLiteral("Failed");
  }
  return QStringLiteral("Unknown");
}

struct FileStat {
  bool exists{false};
  std::int64_t size_bytes{0};
  std::int64_t modified_ms{0};
};

FileStat statFile(const QString& path) {
  FileStat st;
  const QFileInfo info(path);
  if (!info.exists() || !info.isFile()) return st;
  st.exists = true;
  st.size_bytes = info.size();
  st.modified_ms = info.lastModified().toMSecsSinceEpoch();
  return st;
}

beatglass::VisualizationFrame buildVisFrame(const beatglass::TrackAnalysisResult& track) {
  beatglass::VisualizationFrame vf{};
  vf.epoch = 1;
  vf.first_frame = 0;
  vf.end_frame = std::max<std::uint64_t>(1, track.total_frames);
  vf.sample_rate = track.sample_rate > 0 ? track.sample_rate : 44100;
  if (!track.waveform.empty()) {
    for (unsigned i = 0; i < beatglass::VisualizationFrame::waveform_size; ++i) {
      const std::size_t idx = std::min<std::size_t>(
          track.waveform.size() - 1,
          (static_cast<std::size_t>(i) * track.waveform.size()) / beatglass::VisualizationFrame::waveform_size);
      vf.minimum[i] = std::clamp(track.waveform[idx].minimum, -1.0f, 1.0f);
      vf.maximum[i] = std::clamp(track.waveform[idx].maximum, -1.0f, 1.0f);
    }
  }
  const std::size_t spec_n = std::min<std::size_t>(track.spectrum.size(), beatglass::VisualizationFrame::spectrum_size);
  for (std::size_t k = 0; k < spec_n; ++k) {
    vf.magnitude[k] = std::isfinite(track.spectrum[k]) ? std::max(0.0f, track.spectrum[k]) : 0.0f;
  }
  return vf;
}
} // namespace

struct AnalysisJobBridge::TrackCacheStore {
  mutable std::mutex mutex;
  sqlite3* db{nullptr};

  ~TrackCacheStore() { close(); }

  void close() {
    std::lock_guard<std::mutex> lock(mutex);
    if (db) {
      sqlite3_close(db);
      db = nullptr;
    }
  }

  bool open(const QString& path) {
    close();
    if (path.isEmpty()) return false;
    const QFileInfo fi(path);
    QDir().mkpath(fi.absolutePath());
    std::lock_guard<std::mutex> lock(mutex);
    if (sqlite3_open(path.toUtf8().constData(), &db) != SQLITE_OK) {
      if (db) { sqlite3_close(db); db = nullptr; }
      return false;
    }
    const char* init_sql =
        "PRAGMA journal_mode=WAL;"
        "PRAGMA synchronous=NORMAL;"
        "CREATE TABLE IF NOT EXISTS track_cache ("
        "  path TEXT PRIMARY KEY,"
        "  size_bytes INTEGER NOT NULL,"
        "  modified_ms INTEGER NOT NULL,"
        "  engine_version TEXT NOT NULL,"
        "  config_id TEXT NOT NULL,"
        "  bpm REAL,"
        "  key_label TEXT NOT NULL DEFAULT '',"
        "  short_key TEXT NOT NULL DEFAULT '',"
        "  camelot TEXT NOT NULL DEFAULT '',"
        "  uncertainty TEXT NOT NULL DEFAULT 'unknown',"
        "  duration_seconds REAL NOT NULL DEFAULT 0,"
        "  format TEXT NOT NULL DEFAULT '',"
        "  payload TEXT NOT NULL"
        ");";
    if (sqlite3_exec(db, init_sql, nullptr, nullptr, nullptr) != SQLITE_OK) {
      sqlite3_close(db);
      db = nullptr;
      return false;
    }
    return true;
  }

  bool put(const QString& path, const FileStat& expected_stat,
           const beatglass::TrackAnalysisResult& track, const QString& payload) {
    if (path.isEmpty() || payload.isEmpty()) return false;
    if (!expected_stat.exists) return false;
    // Re-verify the file has not changed between pre-decode stat and cache commit.
    const auto post_stat = statFile(path);
    if (!post_stat.exists ||
        post_stat.size_bytes != expected_stat.size_bytes ||
        post_stat.modified_ms != expected_stat.modified_ms) {
      return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    if (!db) return false;
    const char* sql =
        "INSERT INTO track_cache(path,size_bytes,modified_ms,engine_version,config_id,"
        "bpm,key_label,short_key,camelot,uncertainty,duration_seconds,format,payload) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?) "
        "ON CONFLICT(path) DO UPDATE SET "
        "size_bytes=excluded.size_bytes,modified_ms=excluded.modified_ms,"
        "engine_version=excluded.engine_version,config_id=excluded.config_id,"
        "bpm=excluded.bpm,key_label=excluded.key_label,short_key=excluded.short_key,"
        "camelot=excluded.camelot,uncertainty=excluded.uncertainty,"
        "duration_seconds=excluded.duration_seconds,format=excluded.format,payload=excluded.payload;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    const QByteArray p_utf8 = path.toUtf8();
    const QByteArray payload_utf8 = payload.toUtf8();
    const std::string key_label = track.track_key.key ? track.track_key.key->label : std::string{};
    const std::string short_key = track.track_key.key ? track.track_key.key->short_label : std::string{};
    const std::string camelot = track.track_key.key ? track.track_key.key->camelot : std::string{};
    const std::string unc = beatglass::uncertainty_label(track.track_key.uncertainty);
    sqlite3_bind_text(stmt, 1, p_utf8.constData(), p_utf8.size(), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, expected_stat.size_bytes);
    sqlite3_bind_int64(stmt, 3, expected_stat.modified_ms);
    sqlite3_bind_text(stmt, 4, track.engine_version.c_str(), static_cast<int>(track.engine_version.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, track.configuration_id.c_str(), static_cast<int>(track.configuration_id.size()), SQLITE_TRANSIENT);
    if (track.bpm && std::isfinite(*track.bpm)) sqlite3_bind_double(stmt, 6, *track.bpm);
    else sqlite3_bind_null(stmt, 6);
    sqlite3_bind_text(stmt, 7, key_label.c_str(), static_cast<int>(key_label.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, short_key.c_str(), static_cast<int>(short_key.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 9, camelot.c_str(), static_cast<int>(camelot.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 10, unc.c_str(), static_cast<int>(unc.size()), SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 11, track.duration_seconds);
    sqlite3_bind_text(stmt, 12, track.format.c_str(), static_cast<int>(track.format.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 13, payload_utf8.constData(), payload_utf8.size(), SQLITE_TRANSIENT);
    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
  }

  QVariantMap summary(const QString& path) const {
    QVariantMap out;
    out.insert(QStringLiteral("found"), false);
    out.insert(QStringLiteral("stale"), false);
    if (path.isEmpty()) return out;
    const auto st = statFile(path);
    std::lock_guard<std::mutex> lock(mutex);
    if (!db) return out;
    const char* sql =
        "SELECT size_bytes,modified_ms,engine_version,config_id,bpm,key_label,short_key,camelot,"
        "uncertainty,duration_seconds,format FROM track_cache WHERE path=?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return out;
    const QByteArray p_utf8 = path.toUtf8();
    sqlite3_bind_text(stmt, 1, p_utf8.constData(), p_utf8.size(), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
      const auto cached_size = sqlite3_column_int64(stmt, 0);
      const auto cached_mtime = sqlite3_column_int64(stmt, 1);
      const char* eng = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
      const char* cfg = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
      const bool version_ok = eng && cfg &&
          std::string_view(eng) == kDefaultEngineVersion &&
          std::string_view(cfg) == kDefaultConfigId;
      const bool fresh = st.exists && version_ok && cached_size == st.size_bytes && cached_mtime == st.modified_ms;
      out.insert(QStringLiteral("found"), fresh);
      out.insert(QStringLiteral("stale"), !fresh);
      if (fresh) {
        if (sqlite3_column_type(stmt, 4) != SQLITE_NULL) {
          out.insert(QStringLiteral("bpm"), sqlite3_column_double(stmt, 4));
        } else {
          out.insert(QStringLiteral("bpm"), 0.0);
        }
        auto str_col = [&](int idx) {
          const auto* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, idx));
          return t ? QString::fromUtf8(t) : QString{};
        };
        out.insert(QStringLiteral("key"), str_col(5));
        out.insert(QStringLiteral("shortKey"), str_col(6));
        out.insert(QStringLiteral("camelot"), str_col(7));
        out.insert(QStringLiteral("uncertainty"), str_col(8));
        out.insert(QStringLiteral("durationSeconds"), sqlite3_column_double(stmt, 9));
        out.insert(QStringLiteral("format"), str_col(10));
      }
    }
    sqlite3_finalize(stmt);
    return out;
  }

  QString payload(const QString& path) const {
    if (path.isEmpty()) return {};
    const auto st = statFile(path);
    if (!st.exists) return {};
    std::lock_guard<std::mutex> lock(mutex);
    if (!db) return {};
    const char* sql =
        "SELECT size_bytes,modified_ms,engine_version,config_id,payload FROM track_cache WHERE path=?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return {};
    const QByteArray p_utf8 = path.toUtf8();
    sqlite3_bind_text(stmt, 1, p_utf8.constData(), p_utf8.size(), SQLITE_TRANSIENT);
    QString result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
      const auto cached_size = sqlite3_column_int64(stmt, 0);
      const auto cached_mtime = sqlite3_column_int64(stmt, 1);
      const char* eng = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
      const char* cfg = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
      const bool fresh = eng && cfg &&
          std::string_view(eng) == kDefaultEngineVersion &&
          std::string_view(cfg) == kDefaultConfigId &&
          cached_size == st.size_bytes && cached_mtime == st.modified_ms;
      if (fresh) {
        const auto* p = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        const int n = sqlite3_column_bytes(stmt, 4);
        if (p && n > 0) result = QString::fromUtf8(p, n);
      }
    }
    sqlite3_finalize(stmt);
    return result;
  }

  int count() const {
    std::lock_guard<std::mutex> lock(mutex);
    if (!db) return 0;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM track_cache;", -1, &stmt, nullptr) != SQLITE_OK) return 0;
    int c = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) c = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return c;
  }
};

struct AnalysisJobBridge::SubmittedRequest {
  QString path;
  QString content_hash;
  std::uint64_t generation{0};
  FileStat pre_stat;
  bool verify_file_identity{false};
  bool is_batch{false};

  bool verifyFileUnchanged() const {
    if (!verify_file_identity) return true;
    if (path.isEmpty() || !pre_stat.exists) return false;
    const auto post_stat = statFile(path);
    if (!post_stat.exists ||
        post_stat.size_bytes != pre_stat.size_bytes ||
        post_stat.modified_ms != pre_stat.modified_ms) {
      return false;
    }
    if (!content_hash.isEmpty()) {
      const auto fp = beatglass::library_detail::fingerprint_file(path.toStdString());
      if (fp.status != beatglass::library_detail::FingerprintStatus::ok) return false;
      if (QString::fromStdString(fp.digest) != content_hash) return false;
    }
    return true;
  }
};

AnalysisJobBridge::AnalysisJobBridge(beatglass::library_detail::JobExecutor& executor, QObject* parent)
    : QObject(parent), runner_(executor), cache_store_(std::make_unique<TrackCacheStore>()) {
  poll_timer_.setInterval(50);
  poll_timer_.setSingleShot(false);
  connect(&poll_timer_, &QTimer::timeout, this, &AnalysisJobBridge::poll);
}

AnalysisJobBridge::~AnalysisJobBridge() = default;

void AnalysisJobBridge::setPresentationTargets(AnalysisPresentation* analysis,
                                               VisualizationPresentationBridge* visualization) noexcept {
  analysis_presentation_ = analysis;
  visualization_bridge_ = visualization;
}

bool AnalysisJobBridge::setCacheDatabasePath(const QString& path) {
  const bool ok = cache_store_ && cache_store_->open(path);
  emit cacheChanged();
  return ok;
}

int AnalysisJobBridge::cachedTrackCount() const noexcept {
  return cache_store_ ? cache_store_->count() : 0;
}

QVariantMap AnalysisJobBridge::cachedTrackSummary(const QString& path) const {
  return cache_store_ ? cache_store_->summary(path) : QVariantMap{};
}

bool AnalysisJobBridge::cacheTrackPayload(const QString& path, const QString& rawPayload) {
  if (path.isEmpty() || rawPayload.isEmpty() || !cache_store_ || !cache_store_->db) return false;
  const auto parsed = beatglass::deserialize_track_analysis_json(rawPayload.toStdString());
  if (!parsed) return false;
  const auto st = statFile(path);
  if (!cache_store_->put(path, st, *parsed, rawPayload)) return false;
  emit trackCacheUpdated(path);
  emit cacheChanged();
  return true;
}

int AnalysisJobBridge::camelotSortIndex(const QString& keyOrCamelot) const {
  return beatglass::camelot_sort_index(keyOrCamelot.toStdString());
}

void AnalysisJobBridge::publishTrackToPresentation(const beatglass::TrackAnalysisResult& track) {
  if (analysis_presentation_) {
    analysis_presentation_->publishTrackAnalysis(track);
  }
  if (visualization_bridge_) {
    visualization_bridge_->clear();
    ++vis_revision_;
    visualization_bridge_->apply(visualization_bridge_->generation(), vis_revision_, buildVisFrame(track));
  }
}

void AnalysisJobBridge::handleCompletedRequest(const SubmittedRequest& req,
                                               const QString& rawPayload,
                                               const QString& displayedText,
                                               bool fileUnchanged) {
  const auto parsed = beatglass::deserialize_track_analysis_json(rawPayload.toStdString());
  const bool matchesActiveSingle = !req.is_batch &&
                                   req.generation == active_generation_ &&
                                   req.path == sourcePath_;

  // Persist strictly under the immutable submitted request path, only if the source file
  // was verified unchanged between submission and decode completion.
  if (parsed && fileUnchanged && cache_store_ && !req.path.isEmpty() && req.pre_stat.exists) {
    if (cache_store_->put(req.path, req.pre_stat, *parsed, rawPayload)) {
      emit cacheChanged();
      emit trackCacheUpdated(req.path);
    }
  }

  if (req.is_batch) {
    if (parsed && fileUnchanged && !req.path.isEmpty() && req.path == sourcePath_) {
      publishTrackToPresentation(*parsed);
    }
    return;
  }

  if (!matchesActiveSingle) {
    // User switched tracks or cancelled while this worker finished:
    // its cache write (if valid) went strictly to req.path; never overwrite the active track UI.
    return;
  }

  if (!fileUnchanged) {
    failureReason_ = QStringLiteral("Source file changed during analysis; discarded stale result.");
    emit failureChanged();
    if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
    status_ = QStringLiteral("Failed");
    emit statusChanged();
    return;
  }

  result_ = displayedText;
  emit resultChanged();
  if (parsed) {
    publishTrackToPresentation(*parsed);
  }
}

bool AnalysisJobBridge::loadCachedTrack(const QString& path) {
  if (!cache_store_ || path.isEmpty()) return false;
  const QString payload = cache_store_->payload(path);
  if (payload.isEmpty()) return false;
  const auto parsed = beatglass::deserialize_track_analysis_json(payload.toStdString());
  if (!parsed) return false;
  // Advance generation and detach polling for any previous track's in-flight job so
  // its completion can cache safely under its own path without clobbering this track.
  ++active_generation_;
  retryable_.reset();
  poll_timer_.stop();
  if (sourcePath_ != path) { sourcePath_ = path; emit sourceChanged(); }
  if (engineVersion_ != QString::fromLatin1(kDefaultEngineVersion) ||
      configurationId_ != QString::fromLatin1(kDefaultConfigId) ||
      analysisMode_ != QStringLiteral("offline")) {
    engineVersion_ = QString::fromLatin1(kDefaultEngineVersion);
    configurationId_ = QString::fromLatin1(kDefaultConfigId);
    analysisMode_ = QStringLiteral("offline");
    emit provenanceChanged();
  }
  const auto displayed = displayedResult(payload.toStdString());
  result_ = QString::fromUtf8(displayed.data(), static_cast<int>(displayed.size()));
  emit resultChanged();
  status_ = QStringLiteral("Complete");
  emit statusChanged();
  publishTrackToPresentation(*parsed);
  return true;
}

bool AnalysisJobBridge::submitFile(const QString& path, const QString& contentHash,
                                   const QString& engineVersion, const QString& configurationId,
                                   const QString& mode) {
  if (engineVersion_ != engineVersion || configurationId_ != configurationId || analysisMode_ != mode) {
    engineVersion_ = engineVersion; configurationId_ = configurationId; analysisMode_ = mode; emit provenanceChanged();
  }
  beatglass::AnalysisIdentity identity;
  identity.content_hash = contentHash.toStdString(); identity.engine_version = engineVersion.toStdString();
  identity.configuration_id = configurationId.toStdString(); identity.mode = mode.toStdString();
  return static_cast<bool>(submit(beatglass::library::make_file_decode_operation(path.toStdString(), std::move(identity))));
}

bool AnalysisJobBridge::submitSelectedFile(const QString& path) {
  if (path.isEmpty()) return false;
  if (loadCachedTrack(path)) return true;
  return reanalyzeSelectedFile(path);
}

bool AnalysisJobBridge::reanalyzeSelectedFile(const QString& path) {
  if (path.isEmpty()) return false;
  const auto fingerprint = beatglass::library_detail::fingerprint_file(path.toStdString());
  if (fingerprint.status != beatglass::library_detail::FingerprintStatus::ok) return false;
  return submitFile(path, QString::fromStdString(fingerprint.digest),
                    QString::fromLatin1(kDefaultEngineVersion),
                    QString::fromLatin1(kDefaultConfigId));
}

int AnalysisJobBridge::submitSelectedFiles(const QStringList& paths) {
  std::vector<beatglass::library::AnalysisOperation> operations;
  operations.reserve(static_cast<std::size_t>(paths.size()));
  for (const auto& path : paths) {
    if (path.isEmpty()) continue;
    const auto fingerprint = beatglass::library_detail::fingerprint_file(path.toStdString());
    if (fingerprint.status != beatglass::library_detail::FingerprintStatus::ok) continue;
    beatglass::AnalysisIdentity identity;
    identity.content_hash = fingerprint.digest;
    identity.engine_version = kDefaultEngineVersion;
    identity.configuration_id = kDefaultConfigId;
    identity.mode = "offline";
    operations.push_back(beatglass::library::make_file_decode_operation(path.toStdString(), std::move(identity)));
  }
  return submitBatch(std::move(operations));
}

std::shared_ptr<beatglass::library::RetryableAnalysis> AnalysisJobBridge::submit(beatglass::library::AnalysisOperation op) {
  if (!recoveryStatus_.isEmpty()) { recoveryStatus_.clear(); emit statusChanged(); }
  const auto sourcePath = QString::fromStdString(op.source.path.string());
  if (sourcePath_ != sourcePath) { sourcePath_ = sourcePath; emit sourceChanged(); }
  if (!op.valid()) {
    failureReason_ = QStringLiteral("Analysis request is missing valid source identity or worker callbacks.");
    emit failureChanged();
    if (frames_ != 0 || total_frames_ != 0 || progress_known_) { frames_ = 0; total_frames_ = 0; progress_known_ = false; emit progressChanged(); }
    if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
    status_ = QStringLiteral("Failed");
    emit statusChanged();
    retryable_.reset(); return {};
  }
  frames_ = 0; total_frames_ = 0; progress_known_ = false;
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  result_.clear();
  emit resultChanged();
  for (const auto& operation : batch_) if (operation) operation->cancel();
  batch_.clear(); batchAccepted_ = batchRejected_ = batchResultsPublished_ = batchFailedCount_ = batchCancelledCount_ = batchCompletedCount_ = 0; batch_total_frames_ = 0; batch_progress_known_ = false; batchLastResult_.clear(); batchLastSource_.clear(); emit batchChanged();

  const std::uint64_t generation = ++active_generation_;
  auto req = std::make_shared<SubmittedRequest>();
  req->path = sourcePath;
  req->content_hash = QString::fromStdString(op.identity.content_hash);
  req->generation = generation;
  req->pre_stat = statFile(sourcePath);
  req->verify_file_identity = req->pre_stat.exists;
  req->is_batch = false;

  auto progress = op.progress;
  auto orig_publish = op.publish;
  auto publish = [orig_publish = std::move(orig_publish), weak_self = weak_self_, req](const std::string& value) {
    if (orig_publish) orig_publish(value);
    if (!weak_self) return;
    const bool unchanged = req->verifyFileUnchanged();
    const auto raw = QString::fromUtf8(value.data(), static_cast<int>(value.size()));
    const auto displayed = displayedResult(value);
    const auto result = QString::fromUtf8(displayed.data(), static_cast<int>(displayed.size()));
    QMetaObject::invokeMethod(weak_self, [weak_self, result, raw, req, unchanged] {
      if (!weak_self) return;
      weak_self->handleCompletedRequest(*req, raw, result, unchanged);
    }, Qt::QueuedConnection);
  };
  op.publish = [weak_self = weak_self_, publish](const std::string& value) {
    if (!weak_self) return;
    publish(value);
  };
  op.progress = [weak_self = weak_self_, progress, generation](auto done, auto total) {
    if (progress) progress(done, total);
    if (!weak_self) return;
    QMetaObject::invokeMethod(weak_self, [weak_self, done, total, generation] {
      if (!weak_self || weak_self->active_generation_ != generation) return;
      weak_self->frames_ = done;
      weak_self->total_frames_ = total;
      weak_self->progress_known_ = total > 0;
      emit weak_self->progressChanged();
    }, Qt::QueuedConnection);
  };
  retryable_ = runner_.submit_retryable(std::move(op));
  status_ = retryable_ && (retryable_->state() == beatglass::library_detail::TrackedState::queued || retryable_->state() == beatglass::library_detail::TrackedState::running) ? QStringLiteral("Queued") : QStringLiteral("Failed");
  if (retryable_) poll_timer_.start();
  emit statusChanged();
  return retryable_;
}

bool AnalysisJobBridge::canCancel() const noexcept {
  if (!retryable_) return false;
  const auto state = retryable_->state();
  return state == beatglass::library_detail::TrackedState::queued || state == beatglass::library_detail::TrackedState::running;
}

bool AnalysisJobBridge::canRetry() const noexcept {
  if (!retryable_) return false;
  const auto state = retryable_->state();
  return state == beatglass::library_detail::TrackedState::cancelled || state == beatglass::library_detail::TrackedState::failed;
}

void AnalysisJobBridge::cancel() {
  if (!canCancel()) return;
  retryable_->cancel();
  if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  if (failureReason_.isEmpty()) { failureReason_ = QStringLiteral("Analysis cancelled before publication; retry is available."); emit failureChanged(); }
  if (status_ != QStringLiteral("Cancelled")) { status_ = QStringLiteral("Cancelled"); emit statusChanged(); }
  poll();
}

void AnalysisJobBridge::retry() {
  if (!canRetry()) return;
  if (retryable_->retry()) {
    if (!recoveryStatus_.isEmpty()) { recoveryStatus_.clear(); emit statusChanged(); }
    if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
    frames_ = retryable_->frames();
    emit progressChanged();
    if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
    status_ = QStringLiteral("Queued"); poll_timer_.start(); emit statusChanged(); poll();
  }
}

void AnalysisJobBridge::discard() {
  if (!retryable_ || canCancel()) return;
  retryable_.reset();
  poll_timer_.stop();
  if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  if (frames_ != 0 || total_frames_ != 0 || progress_known_) { frames_ = 0; total_frames_ = 0; progress_known_ = false; emit progressChanged(); }
  if (status_ != QStringLiteral("Idle")) { status_ = QStringLiteral("Idle"); emit statusChanged(); }
  recoveryStatus_ = QStringLiteral("Single analysis recovery discarded"); emit statusChanged();
}

int AnalysisJobBridge::submitBatch(std::vector<beatglass::library::AnalysisOperation> operations, int priority) {
  if (!recoveryStatus_.isEmpty()) { recoveryStatus_.clear(); emit statusChanged(); }
  if (frames_ != 0 || total_frames_ != 0 || progress_known_) { frames_ = 0; total_frames_ = 0; progress_known_ = false; emit progressChanged(); }
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  if (retryable_ && canCancel()) retryable_->cancel();
  retryable_.reset();
  const std::uint64_t batch_generation = ++active_generation_;
  if (!sourcePath_.isEmpty()) { sourcePath_.clear(); emit sourceChanged(); }
  batch_.clear(); batchAccepted_ = batchRejected_ = batchResultsPublished_ = batchFailedCount_ = batchCancelledCount_ = batchCompletedCount_ = 0; batch_total_frames_ = 0; batch_progress_known_ = false; batchLastResult_.clear(); batchLastSource_.clear();
  if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
  for (auto& operation : operations) {
    if (static_cast<int>(batch_.size()) >= batchCapacity_) { ++batchRejected_; continue; }
    const auto sourcePath = QString::fromStdString(operation.source.path.string());
    auto req = std::make_shared<SubmittedRequest>();
    req->path = sourcePath;
    req->content_hash = QString::fromStdString(operation.identity.content_hash);
    req->generation = batch_generation;
    req->pre_stat = statFile(sourcePath);
    req->verify_file_identity = req->pre_stat.exists;
    req->is_batch = true;

    auto publish = operation.publish;
    operation.publish = [weak_self = weak_self_, publish, req](const std::string& value) {
      if (publish) publish(value);
      if (!weak_self) return;
      const bool unchanged = req->verifyFileUnchanged();
      const auto raw = QString::fromUtf8(value.data(), static_cast<int>(value.size()));
      const auto displayed = displayedResult(value);
      const auto result = QString::fromUtf8(displayed.data(), static_cast<int>(displayed.size()));
      QMetaObject::invokeMethod(weak_self, [weak_self, result, raw, req, unchanged] {
        if (!weak_self) return;
        if (req->generation == weak_self->active_generation_) {
          ++weak_self->batchResultsPublished_;
          weak_self->batchLastResult_ = result;
          weak_self->batchLastSource_ = req->path;
          emit weak_self->batchChanged();
        }
        weak_self->handleCompletedRequest(*req, raw, result, unchanged);
      }, Qt::QueuedConnection);
    };
    const auto source_total = operation.source.size_bytes;
    auto retained = runner_.submit_retryable(std::move(operation), priority);
    if (!retained) { ++batchRejected_; continue; }
    batch_.push_back(std::move(retained));
    ++batchAccepted_;
    if (batchAccepted_ == 1) {
      batch_total_frames_ = source_total;
      batch_progress_known_ = source_total > 0;
    } else if (batch_progress_known_ && !addBatchTotal(batch_total_frames_, source_total)) {
      batch_progress_known_ = false;
    }
  }
  emit batchChanged();
  if (!batch_.empty()) {
    if (status_ != QStringLiteral("Queued")) { status_ = QStringLiteral("Queued"); emit statusChanged(); }
    poll_timer_.start();
  } else if (batchRejected_ != 0 && status_ != QStringLiteral("Failed")) {
    status_ = QStringLiteral("Failed"); emit statusChanged();
  }
  return batchAccepted_;
}

void AnalysisJobBridge::cancelBatch() {
  for (const auto& operation : batch_) if (operation) operation->cancel();
  batchResultsPublished_ = batchFailedCount_ = batchCancelledCount_ = batchCompletedCount_ = 0; batch_total_frames_ = 0; batch_progress_known_ = false; batchLastResult_.clear(); batchLastSource_.clear();
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  emit batchChanged();
  if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
  if (!batch_.empty() && status_ != QStringLiteral("Cancelled")) { status_ = QStringLiteral("Cancelled"); emit statusChanged(); }
  poll();
}

bool AnalysisJobBridge::retryBatch() {
  bool accepted = false;
  for (const auto& operation : batch_) if (operation && operation->retry()) accepted = true;
  if (accepted) {
    if (!recoveryStatus_.isEmpty()) { recoveryStatus_.clear(); emit statusChanged(); }
    if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
    if (frames_ != 0 || total_frames_ != 0 || progress_known_) { frames_ = 0; total_frames_ = 0; progress_known_ = false; emit progressChanged(); }
    batchResultsPublished_ = batchFailedCount_ = batchCancelledCount_ = batchCompletedCount_ = 0; batchLastResult_.clear(); batchLastSource_.clear();
    if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
    poll_timer_.start(); emit statusChanged(); poll();
  }
  return accepted;
}

void AnalysisJobBridge::discardBatch() {
  bool terminal = !batch_.empty();
  for (const auto& operation : batch_) terminal = terminal && operation && !(
      operation->state() == beatglass::library_detail::TrackedState::queued ||
      operation->state() == beatglass::library_detail::TrackedState::running);
  if (!terminal) return;
  batch_.clear();
  batchAccepted_ = batchRejected_ = batchResultsPublished_ = batchFailedCount_ = batchCancelledCount_ = batchCompletedCount_ = 0; batch_total_frames_ = 0; batch_progress_known_ = false;
  batchLastResult_.clear(); batchLastSource_.clear();
  poll_timer_.stop();
  if (!result_.isEmpty()) { result_.clear(); emit resultChanged(); }
  if (!failureReason_.isEmpty()) { failureReason_.clear(); emit failureChanged(); }
  if (frames_ != 0 || total_frames_ != 0 || progress_known_) { frames_ = 0; total_frames_ = 0; progress_known_ = false; emit progressChanged(); }
  if (status_ != QStringLiteral("Idle")) { status_ = QStringLiteral("Idle"); emit statusChanged(); }
  recoveryStatus_ = QStringLiteral("Batch analysis recovery discarded"); emit statusChanged();
  emit batchChanged();
}

void AnalysisJobBridge::poll() {
  if (!retryable_ && batch_.empty()) return;
  if (!retryable_ && !batch_.empty()) {
    bool active = false, failed = false, cancelled = false;
    int failed_count = 0, cancelled_count = 0, completed_count = 0;
    qulonglong total = 0;
    for (const auto& operation : batch_) {
      if (!operation) continue;
      const auto state = operation->state(); total += operation->frames();
      active = active || state == beatglass::library_detail::TrackedState::queued || state == beatglass::library_detail::TrackedState::running;
      failed = failed || state == beatglass::library_detail::TrackedState::failed;
      if (state == beatglass::library_detail::TrackedState::failed) ++failed_count;
      if (state == beatglass::library_detail::TrackedState::cancelled) ++cancelled_count;
      if (state == beatglass::library_detail::TrackedState::completed) ++completed_count;
      cancelled = cancelled || state == beatglass::library_detail::TrackedState::cancelled;
    }
    if (frames_ != total) { frames_ = total; emit progressChanged(); }
    if (batch_total_frames_ != 0) batch_progress_known_ = true;
    else batch_progress_known_ = false;
    if (batchFailedCount_ != failed_count) { batchFailedCount_ = failed_count; emit batchChanged(); }
    if (batchCancelledCount_ != cancelled_count) { batchCancelledCount_ = cancelled_count; emit batchChanged(); }
    if (batchCompletedCount_ != completed_count) { batchCompletedCount_ = completed_count; emit batchChanged(); }
    const auto next = active ? QStringLiteral("Running") : failed ? QStringLiteral("Failed") : cancelled ? QStringLiteral("Cancelled") : QStringLiteral("Complete");
    if (status_ != next) { status_ = next; emit statusChanged(); }
    if (next == QStringLiteral("Cancelled") && failureReason_.isEmpty()) { failureReason_ = QStringLiteral("Analysis batch cancelled before publication; retry is available."); emit failureChanged(); }
    if (next == QStringLiteral("Failed") && failureReason_.isEmpty()) { failureReason_ = QStringLiteral("One or more batch operations failed before publishing a verified result."); failureReason_ += QStringLiteral(" Retry is available."); emit failureChanged(); }
    if (!active) poll_timer_.stop();
    return;
  }
  const auto next = stateText(retryable_->state());
  if (frames_ != retryable_->frames()) { frames_ = retryable_->frames(); emit progressChanged(); }
  if (status_ != next) { status_ = next; emit statusChanged(); }
  if (next == QStringLiteral("Cancelled") && failureReason_.isEmpty()) { failureReason_ = QStringLiteral("Analysis cancelled before publication; retry is available."); emit failureChanged(); }
  if (next == QStringLiteral("Failed") && failureReason_.isEmpty()) { failureReason_ = QStringLiteral("Worker analysis failed before publishing a verified result; retry is available."); emit failureChanged(); }
  if (!canCancel()) poll_timer_.stop();
}

void AnalysisJobBridge::setStatus() { poll(); }
