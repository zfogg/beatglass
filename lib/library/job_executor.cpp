#include "beatglass/library/detail/job_executor.hpp"
#include "beatglass/core/telemetry.hpp"
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>
namespace beatglass::library_detail {
struct JobHandle::State {
  mutable std::mutex mutex;
  std::stop_source stop;
  TrackedState status{TrackedState::queued};
  std::uint64_t frames{};
};
JobHandle::JobHandle(std::shared_ptr<State> state) : state_(std::move(state)) {}
void JobHandle::cancel() {
  {
    std::lock_guard lock(state_->mutex);
    if (state_->status != TrackedState::queued && state_->status != TrackedState::running) return;
    if (state_->status == TrackedState::queued) state_->status = TrackedState::cancelled;
  }
  // A cancellation begun while running can race terminal publication. Never
  // invoke stop callbacks while holding the state mutex.
  state_->stop.request_stop();
}
TrackedState JobHandle::state() const { std::lock_guard lock(state_->mutex); return state_->status; }
std::uint64_t JobHandle::frames() const { std::lock_guard lock(state_->mutex); return state_->frames; }
struct JobExecutor::Impl {
  struct Job { int priority; Work work; std::shared_ptr<JobHandle> handle; };
  explicit Impl(std::size_t n) : capacity(n), worker([this](std::stop_token stop) { run(stop); }) {
    telemetry::record_metric(telemetry::MetricId::library_queue_capacity, static_cast<double>(n));
    telemetry::record_metric(telemetry::MetricId::library_queue_depth, 0.0);
  }
  void run(std::stop_token stop) {
    for (;;) {
      Work work;
      std::size_t remaining = 0;
      {
        std::unique_lock lock(mutex);
        ready.wait(lock, [this] { return stopping || !queue.empty(); });
        if (stopping) return;
        work = std::move(queue.front().work); queue.pop_front();
        remaining = queue.size();
      }
      telemetry::record_metric(telemetry::MetricId::library_queue_depth, static_cast<double>(remaining));
      try { work(stop); } catch (...) { /* Adapter must report its own errors. */ }
    }
  }
  std::size_t capacity;
  std::mutex mutex;
  std::condition_variable ready;
  std::deque<Job> queue;
  bool stopping = false;
  void prune_cancelled() {
    queue.erase(std::remove_if(queue.begin(), queue.end(), [](const Job& job) {
      return job.handle && job.handle->state() == TrackedState::cancelled;
    }), queue.end());
  }
  std::jthread worker;
};
JobExecutor::JobExecutor(std::size_t capacity) : impl_(std::make_unique<Impl>(capacity)) {}
JobExecutor::~JobExecutor() { shutdown(); }
bool JobExecutor::submit(int priority, Work work) {
  if (!work) return false;
  std::lock_guard lock(impl_->mutex);
  impl_->prune_cancelled();
  if (impl_->stopping || impl_->queue.size() >= impl_->capacity) return false;
  auto pos = std::find_if(impl_->queue.begin(), impl_->queue.end(), [priority](const Impl::Job& job) { return job.priority < priority; });
  impl_->queue.insert(pos, Impl::Job{priority, std::move(work), {}});
  telemetry::record_metric(telemetry::MetricId::library_queue_depth, static_cast<double>(impl_->queue.size()));
  impl_->ready.notify_one();
  return true;
}
std::shared_ptr<JobHandle> JobExecutor::submit_tracked(int priority, TrackedWork work) {
  if (!work) return {};
  auto state = std::make_shared<JobHandle::State>();
  auto handle = std::shared_ptr<JobHandle>(new JobHandle(state));
  const auto parent_context = telemetry::current_context();
  Work wrapped = [state, parent_context, work = std::move(work)](std::stop_token shutdown) {
    {
      std::lock_guard lock(state->mutex);
      if (state->status == TrackedState::cancelled) return;
      state->status = TrackedState::running;
    }
    const auto* parent_ptr = parent_context.valid ? &parent_context : nullptr;
    telemetry::SpanScope span(telemetry::OperationId::library_analysis, parent_ptr);
    std::stop_callback on_shutdown(shutdown, [state] { state->stop.request_stop(); });
    auto progress = [state](std::uint64_t frames) { std::lock_guard lock(state->mutex); if (state->status == TrackedState::running && frames > state->frames) state->frames = frames; };
    TrackedState result = TrackedState::failed;
    try { result = work(state->stop.get_token(), progress); } catch (...) {}
    if (result != TrackedState::completed && result != TrackedState::cancelled && result != TrackedState::failed) result = TrackedState::failed;
    if (result == TrackedState::completed) {
      span.set_outcome(telemetry::Outcome::success);
    } else if (result == TrackedState::cancelled) {
      span.set_outcome(telemetry::Outcome::cancelled);
    } else {
      span.set_error("library.job.failed", "Tracked analysis job failed");
    }
    std::lock_guard lock(state->mutex); state->status = result;
  };
  std::lock_guard lock(impl_->mutex);
  impl_->prune_cancelled();
  if (impl_->stopping || impl_->queue.size() >= impl_->capacity) return {};
  auto pos = std::find_if(impl_->queue.begin(), impl_->queue.end(), [priority](const Impl::Job& job) { return job.priority < priority; });
  impl_->queue.insert(pos, Impl::Job{priority, std::move(wrapped), handle});
  telemetry::record_metric(telemetry::MetricId::library_queue_depth, static_cast<double>(impl_->queue.size()));
  impl_->ready.notify_one();
  return handle;
}
void JobExecutor::shutdown() {
  std::deque<Impl::Job> discarded;
  {
    std::lock_guard lock(impl_->mutex);
    if (impl_->stopping) return;
    impl_->stopping = true;
    discarded.swap(impl_->queue);
  }
  telemetry::record_metric(telemetry::MetricId::library_queue_depth, 0.0);
  impl_->worker.request_stop();
  impl_->ready.notify_all();
  for (const auto& job : discarded) if (job.handle) job.handle->cancel();
  discarded.clear();
  if (impl_->worker.joinable()) impl_->worker.join();
}
}
