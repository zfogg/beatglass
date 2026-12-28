#pragma once
#include <cerrno>
#include <chrono>
#include <string>

namespace beatglass::linux_audio::detail {
/** Default upper bound for waiting on PipeWire playback stream format negotiation and readiness. */
inline constexpr std::chrono::milliseconds kDefaultPipeWirePlaybackOpenTimeout{2000};

/** Portable mirror of PipeWire ``pw_stream_state`` values relevant to playback lifecycle. */
enum class PlaybackStreamState {
  error,
  unconnected,
  connecting,
  paused,
  streaming,
};

/** Outcome of a ``SPA_PARAM_Format`` callback on a PipeWire playback stream. */
enum class PlaybackFormatStatus {
  valid,
  incompatible,
  cleared,
};

/** Aggregate status of the PipeWire playback ``open()`` negotiation handshake. */
enum class PlaybackHandshakeStatus {
  pending,
  ready,
  failed,
};

/** Control-thread handshake state machine for ``PipeWirePlaybackBackend::open()``.
 * Own and mutate exclusively while holding the PipeWire thread loop lock (or an
 * equivalent control mutex in unit tests). Never call from the real-time audio
 * ``process`` callback. Failure states are sticky until ``reset()`` is called,
 * and override an earlier ``ready`` transition if a stream loses its sink or
 * errors before the waiting control thread wakes up. */
class PlaybackHandshake {
public:
  /** Reset all handshake tracking state prior to calling ``pw_stream_connect``. */
  void reset() noexcept {
    status_ = PlaybackHandshakeStatus::pending;
    stream_state_ = PlaybackStreamState::unconnected;
    format_negotiated_ = false;
    saw_connecting_ = false;
    error_.clear();
  }

  /** Record a ``SPA_PARAM_Format`` update from the control loop thread.
   * Returns ``true`` when ``status()`` transitions into ``ready`` or ``failed``. */
  bool on_param_changed(PlaybackFormatStatus format) {
    if (format == PlaybackFormatStatus::valid) {
      if (status_ == PlaybackHandshakeStatus::failed) {
        return false;
      }
      format_negotiated_ = true;
      if (status_ == PlaybackHandshakeStatus::pending &&
          (stream_state_ == PlaybackStreamState::paused ||
           stream_state_ == PlaybackStreamState::streaming)) {
        status_ = PlaybackHandshakeStatus::ready;
        return true;
      }
      return false;
    }

    format_negotiated_ = false;
    const bool transitioned = status_ != PlaybackHandshakeStatus::failed;
    status_ = PlaybackHandshakeStatus::failed;
    if (error_.empty()) {
      error_ = (format == PlaybackFormatStatus::incompatible)
                   ? "PipeWire negotiated an incompatible playback audio format"
                   : "PipeWire cleared negotiated playback audio format";
    }
    return transitioned;
  }

  /** Record a stream state transition from the control loop thread.
   * Returns ``true`` when ``status()`` transitions into ``ready`` or ``failed``. */
  bool on_state_changed(PlaybackStreamState old_state,
                        PlaybackStreamState new_state,
                        const char* stream_error = nullptr) {
    stream_state_ = new_state;
    if (new_state == PlaybackStreamState::connecting) {
      saw_connecting_ = true;
      return false;
    }
    if (new_state == PlaybackStreamState::error) {
      const bool transitioned = status_ != PlaybackHandshakeStatus::failed;
      status_ = PlaybackHandshakeStatus::failed;
      if (error_.empty()) {
        if (stream_error && *stream_error) {
          error_ = std::string("PipeWire playback stream error: ") + stream_error;
        } else {
          error_ = "PipeWire playback stream entered error state";
        }
      }
      return transitioned;
    }
    if (new_state == PlaybackStreamState::unconnected) {
      if (old_state != PlaybackStreamState::unconnected || saw_connecting_) {
        const bool transitioned = status_ != PlaybackHandshakeStatus::failed;
        status_ = PlaybackHandshakeStatus::failed;
        if (error_.empty()) {
          error_ = "PipeWire playback stream disconnected";
        }
        return transitioned;
      }
      return false;
    }
    if (new_state == PlaybackStreamState::paused ||
        new_state == PlaybackStreamState::streaming) {
      saw_connecting_ = true;
      if (status_ == PlaybackHandshakeStatus::pending && format_negotiated_) {
        status_ = PlaybackHandshakeStatus::ready;
        return true;
      }
      return false;
    }
    return false;
  }

  /** Record stream destruction from the ``destroy`` control callback.
   * Returns ``true`` when ``status()`` transitions into ``failed``. */
  bool on_destroy() {
    format_negotiated_ = false;
    const bool transitioned = status_ != PlaybackHandshakeStatus::failed;
    status_ = PlaybackHandshakeStatus::failed;
    if (error_.empty()) {
      error_ = "PipeWire playback stream was destroyed";
    }
    return transitioned;
  }

  /** Record a fatal PipeWire core/daemon error on the stream's connection.
   * Returns ``true`` when ``status()`` transitions into ``failed``. */
  bool on_core_error(int error_code, const char* message = nullptr) {
    format_negotiated_ = false;
    const bool transitioned = status_ != PlaybackHandshakeStatus::failed;
    status_ = PlaybackHandshakeStatus::failed;
    if (error_.empty()) {
      if (message && *message) {
        error_ = std::string("PipeWire daemon error: ") + message;
      } else {
        error_ = "PipeWire daemon reported playback error (" + std::to_string(error_code) + ")";
      }
    }
    return transitioned;
  }

  /** Record an immediate synchronous failure returned by ``pw_stream_connect``. */
  void on_connect_failed(int error_code) {
    format_negotiated_ = false;
    status_ = PlaybackHandshakeStatus::failed;
    if (error_.empty()) {
      error_ = "Could not connect PipeWire playback stream (" + std::to_string(error_code) + ")";
    }
  }

  /** Fail a still-pending handshake when the bounded open timeout expires. */
  void on_timeout() {
    if (status_ == PlaybackHandshakeStatus::pending) {
      status_ = PlaybackHandshakeStatus::failed;
      if (error_.empty()) {
        error_ = format_negotiated_
                     ? "Timed out waiting for PipeWire playback stream to become ready"
                     : "Timed out waiting for PipeWire playback format negotiation";
      }
    }
  }

  /** Fail a still-pending handshake when the underlying wait primitive returns an error. */
  void on_wait_error(int error_code) {
    if (status_ == PlaybackHandshakeStatus::pending) {
      status_ = PlaybackHandshakeStatus::failed;
      if (error_.empty()) {
        error_ = "Failed while waiting for PipeWire playback handshake (" +
                 std::to_string(error_code) + ")";
      }
    }
  }

  /** Return the current handshake status. */
  PlaybackHandshakeStatus status() const noexcept { return status_; }
  /** True when valid format negotiation completed and the stream reached paused or streaming. */
  bool is_ready() const noexcept { return status_ == PlaybackHandshakeStatus::ready; }
  /** True when the handshake or stream encountered a terminal error, disconnect, or timeout. */
  bool is_failed() const noexcept { return status_ == PlaybackHandshakeStatus::failed; }
  /** True when a valid F32 audio format matching the requested rate and channels is active. */
  bool format_negotiated() const noexcept { return format_negotiated_; }
  /** Return the most recently observed stream state. */
  PlaybackStreamState stream_state() const noexcept { return stream_state_; }
  /** Return the diagnostic message explaining why the handshake failed, if any. */
  const std::string& error() const noexcept { return error_; }

private:
  PlaybackHandshakeStatus status_{PlaybackHandshakeStatus::pending};
  PlaybackStreamState stream_state_{PlaybackStreamState::unconnected};
  bool format_negotiated_{false};
  bool saw_connecting_{false};
  std::string error_;
};

/** Run a PipeWire stream connect and bounded ready/negotiated wait under the caller's control lock.
 * Invokes ``connect_fn()`` (returning ``>= 0`` on success or negative errno), then waits via
 * ``wait_fn()`` while ``handshake.status() == PlaybackHandshakeStatus::pending`` until ready,
 * failed, or ``timeout`` elapses. Sets ``waiting_flag`` to ``true`` only while blocked in the
 * wait loop so loop-thread control callbacks can signal wakeups without waking outside ``open()``. */
template <typename ConnectFn, typename WaitFn>
bool run_playback_handshake(PlaybackHandshake& handshake,
                            bool& waiting_flag,
                            std::chrono::milliseconds timeout,
                            ConnectFn&& connect_fn,
                            WaitFn&& wait_fn) {
  handshake.reset();
  if (timeout <= std::chrono::milliseconds::zero()) {
    handshake.on_timeout();
    return false;
  }
  const int connect_rc = connect_fn();
  if (connect_rc < 0) {
    handshake.on_connect_failed(connect_rc);
    return false;
  }
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  waiting_flag = true;
  while (handshake.status() == PlaybackHandshakeStatus::pending) {
    if (std::chrono::steady_clock::now() >= deadline) {
      handshake.on_timeout();
      break;
    }
    const int wait_rc = wait_fn();
    if (handshake.status() != PlaybackHandshakeStatus::pending) {
      break;
    }
    if (wait_rc == -ETIMEDOUT || wait_rc == ETIMEDOUT ||
        std::chrono::steady_clock::now() >= deadline) {
      handshake.on_timeout();
      break;
    }
    if (wait_rc < 0 && wait_rc != -EINTR) {
      handshake.on_wait_error(wait_rc);
      break;
    }
  }
  waiting_flag = false;
  return handshake.is_ready();
}
} // namespace beatglass::linux_audio::detail
