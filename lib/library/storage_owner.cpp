#include "beatglass/library/storage_owner.hpp"
#include "beatglass/core/telemetry.hpp"
#include <stdexcept>
namespace beatglass::library {
bool StorageOwner::open(const StorageConfig& config, std::string* diagnostic) {
  telemetry::SpanScope span(telemetry::OperationId::library_storage_open);
  close();
  if (diagnostic) diagnostic->clear();
  if (!valid_storage_config(config, diagnostic)) {
    span.set_error("storage.config.invalid", diagnostic ? *diagnostic : "Invalid storage configuration");
    return false;
  }
  try { cache_ = std::make_unique<library_detail::SqliteCache>(config.database_path.string()); return true; }
  catch (const std::exception& e) {
    // A failed reopen must never leave a partially constructed cache usable.
    cache_.reset();
    if (diagnostic) *diagnostic = e.what();
    span.set_error("storage.open.failed", e.what());
    telemetry::log(telemetry::LogSeverity::error, std::string("Storage open failed: ") + e.what(), __FILE__, __LINE__, __func__);
    return false;
  }
}
void StorageOwner::close() noexcept { cache_.reset(); }
std::vector<library_detail::RetryableRun> StorageOwner::retryable_runs(std::size_t limit) const {
  return cache_ ? cache_->retryable_runs(limit) : std::vector<library_detail::RetryableRun>{};
}
std::optional<library_detail::RetryableRun> StorageOwner::retryable_run(const std::string& id) const {
  if (!cache_) return std::nullopt;
  try { return cache_->retryable_run(id); }
  catch (const std::invalid_argument&) { return std::nullopt; }
}
bool StorageOwner::discard_retryable(const std::string& id) { return cache_ ? cache_->discard_retryable(id) : false; }
std::size_t StorageOwner::discard_retryable(const std::vector<std::string>& ids) { return cache_ ? cache_->discard_retryable(ids) : 0; }
bool StorageOwner::find_cached(const AnalysisIdentity& identity, std::string& result) const {
  return cache_ && cache_->find({identity.content_hash, identity.engine_version, identity.configuration_id, identity.mode}, result);
}
bool StorageOwner::invalidate_cached(const AnalysisIdentity& identity) {
  return cache_ && cache_->invalidate({identity.content_hash, identity.engine_version, identity.configuration_id, identity.mode});
}
library_detail::Publish StorageOwner::publish_analysis(const std::string& run_id, const AnalysisOperation& operation,
                                                       std::stop_token stop) {
  if (!cache_) return library_detail::Publish::error;
  return publish_operation(*cache_, run_id, operation, stop);
}
CacheAdmission StorageOwner::admit_analysis(const std::string& run_id, const AnalysisIdentity& identity, const std::string& source_path, const std::string& decoder_snapshot) {
  if (!cache_) return {};
  return ::beatglass::library::admit_analysis(*cache_, run_id, identity, source_path, decoder_snapshot);
}
}
