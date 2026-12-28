#pragma once
#include <QString>
#include <QStringList>
#include <cstdint>
#include <vector>

/** Non-zero when ``--screenshot`` and ``--screenshot-overlay`` CLI capture is compiled in.
 * Enabled in Debug builds (``!defined(NDEBUG)``) and disabled in ``Release``/``RelWithDebInfo``/``MinSizeRel``. */
#if !defined(BEATGLASS_SCREENSHOT_CLI_ENABLED)
#if !defined(NDEBUG)
#define BEATGLASS_SCREENSHOT_CLI_ENABLED 1
#else
#define BEATGLASS_SCREENSHOT_CLI_ENABLED 0
#endif
#endif

#if BEATGLASS_SCREENSHOT_CLI_ENABLED
#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <functional>

class QImage;
class QQuickWindow;
#endif

namespace beatglass::desktop {
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
/** Operating-system family used for default screenshot directory selection (Debug builds only). */
enum class ScreenshotPlatform {
  Linux,
  Windows,
  MacOS,
  Other,
};

/** Window targeted by a ``--screenshot`` or ``--screenshot-overlay`` capture request (Debug builds only). */
enum class ScreenshotTarget {
  MainWindow,
  Overlay,
};

/** Parsed CLI request for a single desktop screenshot occurrence (Debug builds only). */
struct ScreenshotRequest {
  /** Window to capture (``MainWindow`` for ``--screenshot``, ``Overlay`` for ``--screenshot-overlay``). */
  ScreenshotTarget target{ScreenshotTarget::MainWindow};
  /** Optional explicit destination path; empty triggers automatic path resolution. */
  QString explicit_path;
  /** Capture delay in nanoseconds after initial render is ready (``0`` for immediate). */
  std::int64_t delay_ns{0};
  /** True when a delay argument was explicitly provided on the command line. */
  bool has_delay{false};
};
#endif

/** Parsed command-line options accepted by ``beatglass-desktop``.
 * Unrecognized arguments are ignored so Qt continues to consume its own options.
 * ``--screenshot`` and ``--screenshot-overlay`` are accepted in Debug builds only and fail fast in
 * ``Release``/``RelWithDebInfo``/``MinSizeRel`` builds. */
struct DesktopCliOptions {
  /** True when ``--help`` or ``-h`` was requested. */
  bool show_help{false};
  /** First ``--database`` path provided, or empty for the default storage path. */
  QString database_path;
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  /** All ``--screenshot`` and ``--screenshot-overlay`` entries in command-line order (Debug builds only). */
  std::vector<ScreenshotRequest> screenshots;
#endif
  /** Non-empty when a Beatglass option, delay syntax, or non-Debug screenshot flag is rejected. */
  QString error;

  /** Return true when at least one screenshot capture was requested (always false in non-Debug builds). */
  bool has_screenshot_request() const noexcept {
#if BEATGLASS_SCREENSHOT_CLI_ENABLED
    return !screenshots.empty();
#else
    return false;
#endif
  }

#if BEATGLASS_SCREENSHOT_CLI_ENABLED
  /** Return true when at least one screenshot targets ``target`` (Debug builds only). */
  bool has_target(ScreenshotTarget target) const noexcept {
    for (const auto& req : screenshots) {
      if (req.target == target) return true;
    }
    return false;
  }
#endif
};

/** Parse ``beatglass-desktop`` CLI arguments (``args[0]`` is the executable name).
 * In Debug builds, handles ``--screenshot`` and ``--screenshot-overlay`` through one shared parser supporting
 * optional path and ``MM:SS.F`` delay arguments and repeated occurrences. In non-Debug builds (``NDEBUG``),
 * rejects ``--screenshot`` and ``--screenshot-overlay`` with a diagnostic error. Pure function with no I/O. */
DesktopCliOptions parse_desktop_cli(const QStringList& args);

/** Return human-readable usage text for ``beatglass-desktop``.
 * Documents ``--screenshot`` and ``--screenshot-overlay`` in Debug builds only. */
QString desktop_cli_usage(const QString& program_name = QStringLiteral("beatglass-desktop"));

#if BEATGLASS_SCREENSHOT_CLI_ENABLED

/** Injectable runtime context for deterministic screenshot destination resolution.
 * All callbacks run synchronously on the caller's thread and must not block indefinitely. */
struct ScreenshotEnvironment {
  /** True when stdio is attached to an interactive terminal. */
  bool is_tty{false};
  /** True when shell-specific environment variables (such as ``SHLVL``, ``TERM``, ``PWD``) are set. */
  bool has_shell_env{false};
  /** Process current working directory. */
  QString current_dir;
  /** OS standard Pictures directory (``QStandardPaths::PicturesLocation``). */
  QString pictures_dir;
  /** OS standard Desktop directory (``QStandardPaths::DesktopLocation``). */
  QString desktop_dir;
  /** User home directory (``QStandardPaths::HomeLocation``). */
  QString home_dir;
  /** Temporary directory (``QStandardPaths::TempLocation``). */
  QString temp_dir;
  /** Active OS family for fallback ordering. */
  ScreenshotPlatform platform{ScreenshotPlatform::Linux};
  /** Timestamp used when synthesizing default screenshot filenames. */
  QDateTime timestamp;
  /** Optional predicate returning true when a path is an existing directory. */
  std::function<bool(const QString& path)> is_existing_dir;
  /** Optional predicate returning true when a directory exists and accepts new files. */
  std::function<bool(const QString& dir_path)> is_dir_writable;
  /** Optional hook creating a directory (including missing parents); returns true on success. */
  std::function<bool(const QString& dir_path)> ensure_dir_exists;
};

/** Result of resolving a single ``.png`` screenshot destination file path. */
struct ResolvedScreenshotPath {
  /** True when a writable ``.png`` destination path was resolved and parent directories exist. */
  bool ok{false};
  /** Resolved absolute ``.png`` file path when ``ok`` is true. */
  QString path;
  /** Diagnostic message when ``ok`` is false. */
  QString error;
};

/** One validated screenshot scheduled for a specific window at a monotonic nanosecond delay. */
struct ScheduledScreenshotShot {
  /** Window targeted by this capture. */
  ScreenshotTarget target{ScreenshotTarget::MainWindow};
  /** Resolved absolute ``.png`` output path. */
  QString output_path;
  /** Target capture delay in nanoseconds from initial render readiness (``>= 0``). */
  std::int64_t delay_ns{0};
};

/** Result of resolving and validating a complete multi-shot screenshot schedule. */
struct ResolvedScreenshotSchedule {
  /** True when all paths and per-target delays are valid, unique, and parent directories are prepared. */
  bool ok{false};
  /** Scheduled shots sorted in ascending order of ``delay_ns``. */
  std::vector<ScheduledScreenshotShot> shots;
  /** Diagnostic message when ``ok`` is false. */
  QString error;

  /** Return true when at least one scheduled shot targets ``target``. */
  bool has_target(ScreenshotTarget target) const noexcept {
    for (const auto& shot : shots) {
      if (shot.target == target) return true;
    }
    return false;
  }
};

/** Non-owning capture job describing the windows and scheduled ``.png`` outputs for one session.
 * All referenced ``QQuickWindow`` objects are owned by the caller and must outlive the session. */
struct ScreenshotCapturePlan {
  /** Main application window; required when any shot targets ``ScreenshotTarget::MainWindow``. */
  QPointer<QQuickWindow> main_window;
  /** Floating DJ overlay window; required when any shot targets ``ScreenshotTarget::Overlay``. */
  QPointer<QQuickWindow> overlay_window;
  /** Scheduled window captures sorted ascending by ``delay_ns``. */
  std::vector<ScheduledScreenshotShot> shots;
};

/** Parse a ``MM:SS.F`` delay string (minutes, two-digit seconds ``00``-``59``, 1-9 fractional digits)
 * into nanoseconds. Right-pads fractional digits with zeros to 9 digits; fails closed on invalid syntax,
 * seconds ``>= 60``, negative values, or integer overflow. */
bool parse_screenshot_delay_ns(const QString& text, std::int64_t* delay_ns_out, QString* error = nullptr);

/** Format a non-negative nanosecond delay as ``MM:SS.F`` for diagnostics (Debug builds only). */
QString format_screenshot_delay(std::int64_t delay_ns);

/** Probe the active process environment, standard paths, OS family, and terminal state.
 * Must be called after ``QGuiApplication`` is constructed when relying on Qt standard paths. */
ScreenshotEnvironment capture_runtime_environment();

/** Return true when ``dir_path`` is a safe shell working directory rather than ``/`` or an app bundle root. */
bool is_usable_shell_cwd(const QString& dir_path);

/** Format a timestamped ``.png`` filename for ``target``.
 * When ``delay_tag`` is non-empty, appends ``-<delay_tag>`` before ``.png``. */
QString default_screenshot_filename(const QDateTime& timestamp,
                                    ScreenshotTarget target = ScreenshotTarget::MainWindow,
                                    const QString& delay_tag = {});

/** Resolve an explicit or default ``.png`` screenshot destination path and create missing parent directories.
 * Appends ``.png`` when an explicit filename has no extension; rejects explicit non-``.png`` extensions
 * with ``ok == false`` and a diagnostic error. */
ResolvedScreenshotPath resolve_screenshot_path(const QString& explicit_path,
                                               const ScreenshotEnvironment& env,
                                               ScreenshotTarget target = ScreenshotTarget::MainWindow,
                                               const QString& delay_tag = {});

/** Validate and resolve all screenshot requests in ``cli`` before launching QML/windows.
 * Fails closed when any two captures resolve to the same canonical/normalized output path, or when
 * any two captures targeting the same window share the same delay in nanoseconds. Captures targeting
 * different windows (``MainWindow`` vs ``Overlay``) may share the same timestamp into distinct files. */
ResolvedScreenshotSchedule resolve_screenshot_schedule(const DesktopCliOptions& cli,
                                                       const ScreenshotEnvironment& env);

/** Atomically write ``image`` explicitly as PNG to ``path``, creating missing parent directories if needed.
 * Rejects non-``.png`` paths and empty images, returning false and populating ``error`` when non-null. */
bool save_screenshot_image(const QImage& image, const QString& path, QString* error = nullptr);

/** Grab ``window`` on the GUI thread via ``QQuickWindow::grabWindow()`` and atomically save as PNG to ``path``.
 * Returns false and populates ``error`` (when non-null) if ``window`` is null or saving fails. */
bool capture_window_png(QQuickWindow* window, const QString& path, QString* error = nullptr);

/** GUI-thread coordinator that waits for required ``QQuickWindow`` readiness and captures scheduled PNG shots.
 * Uses a monotonic ``QElapsedTimer`` starting at initial render readiness (``t = 0``) and ``Qt::PreciseTimer``
 * for delayed captures. Does not own target windows; ``start()`` and all signals execute on the GUI thread. */
class ScreenshotCaptureSession final : public QObject {
  Q_OBJECT
public:
  /** Construct a capture session for ``plan``.
   * ``settle_ms`` delays slightly after ``frameSwapped`` so QML layout polish completes;
   * ``fallback_timeout_ms`` bounds initial readiness waiting on offscreen or throttled backends. */
  explicit ScreenshotCaptureSession(ScreenshotCapturePlan plan,
                                    int settle_ms = 50,
                                    int fallback_timeout_ms = 500,
                                    QObject* parent = nullptr);
  /** Destroy the capture session and stop active timers. */
  ~ScreenshotCaptureSession() override;

  /** Begin observing required windows and schedule captures on the GUI thread. */
  void start();

signals:
  /** Emitted on the GUI thread each time an individual ``.png`` output is successfully written. */
  void shotCaptured(const QString& saved_path);
  /** Emitted once after all planned captures and PNG writes have succeeded or failed. */
  void finished(bool ok, const QStringList& saved_paths, const QString& error);

private:
  struct WindowReadyState {
    QPointer<QQuickWindow> window;
    QString label;
    bool required{false};
    bool ready{false};
    bool frame_seen{false};
    QTimer* settle_timer{nullptr};
    QTimer* fallback_timer{nullptr};
  };

  void armWindow(WindowReadyState& state);
  void markWindowReady(WindowReadyState& state);
  void beginScheduleIfReady();
  void scheduleNextShot();
  void captureCurrentShot();
  void completeSession();

  ScreenshotCapturePlan plan_;
  WindowReadyState main_state_;
  WindowReadyState overlay_state_;
  QElapsedTimer monotonic_clock_;
  QTimer* shot_timer_{nullptr};
  QStringList saved_paths_;
  QString first_error_;
  std::size_t next_shot_index_{0};
  int settle_ms_{50};
  int fallback_timeout_ms_{500};
  bool started_{false};
  bool schedule_started_{false};
  bool finished_{false};
};
#endif // BEATGLASS_SCREENSHOT_CLI_ENABLED
} // namespace beatglass::desktop
