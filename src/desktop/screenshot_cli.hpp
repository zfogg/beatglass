#pragma once
#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <cstdint>
#include <functional>
#include <vector>

class QImage;
class QQuickWindow;

namespace beatglass::desktop {
/** Operating-system family used for default screenshot directory selection. */
enum class ScreenshotPlatform {
  Linux,
  Windows,
  MacOS,
  Other,
};

/** Parsed CLI request for a single desktop screenshot occurrence. */
struct ScreenshotRequest {
  /** True when this screenshot entry is enabled. */
  bool enabled{false};
  /** Optional explicit destination path; empty triggers automatic path resolution. */
  QString explicit_path;
  /** Capture delay in nanoseconds after initial render is ready (``0`` for immediate). */
  std::int64_t delay_ns{0};
  /** True when a delay argument was explicitly provided on the command line. */
  bool has_delay{false};
};

/** Parsed command-line options accepted by ``beatglass-desktop``.
 * Unrecognized arguments are ignored so Qt continues to consume its own options. */
struct DesktopCliOptions {
  /** True when ``--help`` or ``-h`` was requested. */
  bool show_help{false};
  /** First ``--database`` path provided, or empty for the default storage path. */
  QString database_path;
  /** All ``--screenshot`` entries in command-line order (composite main + overlay on ``#000000``). */
  std::vector<ScreenshotRequest> screenshots;
  /** Standalone floating DJ overlay screenshot request (``--screenshot-overlay``). */
  ScreenshotRequest overlay_screenshot;
  /** Non-empty when a Beatglass option or delay syntax is malformed. */
  QString error;

  /** Return true when at least one composite or overlay-only screenshot capture was requested. */
  bool has_screenshot_request() const noexcept {
    return !screenshots.empty() || overlay_screenshot.enabled;
  }
};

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

/** One validated composite screenshot scheduled at a monotonic nanosecond delay. */
struct ScheduledScreenshotShot {
  /** Resolved absolute ``.png`` output path. */
  QString output_path;
  /** Target capture delay in nanoseconds from initial render readiness (``>= 0``). */
  std::int64_t delay_ns{0};
};

/** Result of resolving and validating a complete multi-shot screenshot schedule. */
struct ResolvedScreenshotSchedule {
  /** True when all paths and delays are valid, unique, and parent directories are prepared. */
  bool ok{false};
  /** Composite shots sorted in ascending order of ``delay_ns``. */
  std::vector<ScheduledScreenshotShot> shots;
  /** Optional standalone overlay-only ``.png`` output path. */
  QString overlay_output_path;
  /** Diagnostic message when ``ok`` is false. */
  QString error;
};

/** Non-owning capture job describing the windows and scheduled ``.png`` outputs for one session.
 * All referenced ``QQuickWindow`` objects are owned by the caller and must outlive the session. */
struct ScreenshotCapturePlan {
  /** Main application window; required when ``shots`` is non-empty. */
  QPointer<QQuickWindow> main_window;
  /** Floating DJ overlay window; required for both composite shots and overlay-only capture. */
  QPointer<QQuickWindow> overlay_window;
  /** Scheduled composite shots (main + overlay on ``#000000``), sorted ascending by ``delay_ns``. */
  std::vector<ScheduledScreenshotShot> shots;
  /** Optional destination ``.png`` path for a standalone overlay-only screenshot. */
  QString overlay_output_path;
  /** Outer margin in pixels around the composited windows on the black canvas. */
  int canvas_padding{32};
  /** Horizontal gap in pixels between the main window and the overlay window. */
  int canvas_gap{32};
};

/** Parse a ``MM:SS.F`` delay string (minutes, two-digit seconds ``00``-``59``, 1-9 fractional digits)
 * into nanoseconds. Right-pads fractional digits with zeros to 9 digits; fails closed on invalid syntax,
 * seconds ``>= 60``, negative values, or integer overflow. */
bool parse_screenshot_delay_ns(const QString& text, std::int64_t* delay_ns_out, QString* error = nullptr);

/** Format a non-negative nanosecond delay as ``MM:SS.F`` for diagnostics. */
QString format_screenshot_delay(std::int64_t delay_ns);

/** Parse ``beatglass-desktop`` CLI arguments (``args[0]`` is the executable name).
 * Supports multiple ``--screenshot`` occurrences with optional filename and ``MM:SS.F`` delay arguments.
 * Pure function with no I/O or global state; malformed flags populate ``DesktopCliOptions::error``. */
DesktopCliOptions parse_desktop_cli(const QStringList& args);

/** Return human-readable usage text for ``beatglass-desktop``. */
QString desktop_cli_usage(const QString& program_name = QStringLiteral("beatglass-desktop"));

/** Probe the active process environment, standard paths, OS family, and terminal state.
 * Must be called after ``QGuiApplication`` is constructed when relying on Qt standard paths. */
ScreenshotEnvironment capture_runtime_environment();

/** Return true when ``dir_path`` is a safe shell working directory rather than ``/`` or an app bundle root. */
bool is_usable_shell_cwd(const QString& dir_path);

/** Format a timestamped ``.png`` filename for composite or standalone overlay screenshots.
 * When ``delay_tag`` is non-empty, appends ``-<delay_tag>`` before ``.png``. */
QString default_screenshot_filename(const QDateTime& timestamp,
                                    bool is_overlay_only = false,
                                    const QString& delay_tag = {});

/** Resolve an explicit or default ``.png`` screenshot destination path and create missing parent directories.
 * Appends ``.png`` when an explicit filename has no extension; rejects explicit non-``.png`` extensions
 * with ``ok == false`` and a diagnostic error. */
ResolvedScreenshotPath resolve_screenshot_path(const QString& explicit_path,
                                               const ScreenshotEnvironment& env,
                                               bool is_overlay_only = false,
                                               const QString& delay_tag = {});

/** Validate and resolve all screenshot requests in ``cli`` before launching QML/windows.
 * Fails closed when any two ``--screenshot`` entries share the same delay in nanoseconds or resolve
 * to the same canonical/normalized output file path. Returns shots sorted ascending by ``delay_ns``. */
ResolvedScreenshotSchedule resolve_screenshot_schedule(const DesktopCliOptions& cli,
                                                       const ScreenshotEnvironment& env);

/** Composite the main desktop window and overlay window side-by-side onto a solid black (``#000000``) canvas.
 * Normalizes device-pixel ratios so physical pixels align cleanly with uniform padding and gap.
 * Returns a null ``QImage`` if either input image is null or empty. */
QImage compose_screenshot_canvas(const QImage& main_image,
                                 const QImage& overlay_image,
                                 int padding = 32,
                                 int gap = 32);

/** Atomically write ``image`` explicitly as PNG to ``path``, creating missing parent directories if needed.
 * Rejects non-``.png`` paths and empty images, returning false and populating ``error`` when non-null. */
bool save_screenshot_image(const QImage& image, const QString& path, QString* error = nullptr);

/** GUI-thread coordinator that waits for initial ``QQuickWindow`` readiness and captures scheduled PNG shots.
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

  /** Begin observing target windows and schedule captures on the GUI thread. */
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
} // namespace beatglass::desktop
