#pragma once
#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <functional>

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

/** Parsed CLI request for capturing a desktop screenshot. */
struct ScreenshotRequest {
  /** True when the corresponding screenshot flag was provided. */
  bool enabled{false};
  /** Optional explicit destination path; empty triggers automatic path resolution. */
  QString explicit_path;
};

/** Parsed command-line options accepted by ``beatglass-desktop``.
 * Unrecognized arguments are ignored so Qt continues to consume its own options. */
struct DesktopCliOptions {
  /** True when ``--help`` or ``-h`` was requested. */
  bool show_help{false};
  /** First ``--database`` path provided, or empty for the default storage path. */
  QString database_path;
  /** Composite main + overlay screenshot request (``--screenshot``). */
  ScreenshotRequest main_screenshot;
  /** Standalone floating DJ overlay screenshot request (``--screenshot-overlay``). */
  ScreenshotRequest overlay_screenshot;
  /** Non-empty when a Beatglass option is malformed (for example ``--screenshot=``). */
  QString error;

  /** Return true when either composite or overlay-only screenshot capture was requested. */
  bool has_screenshot_request() const noexcept {
    return main_screenshot.enabled || overlay_screenshot.enabled;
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

/** Result of resolving a ``.png`` screenshot destination file path. */
struct ResolvedScreenshotPath {
  /** True when a writable ``.png`` destination path was resolved and parent directories exist. */
  bool ok{false};
  /** Resolved absolute ``.png`` file path when ``ok`` is true. */
  QString path;
  /** Diagnostic message when ``ok`` is false. */
  QString error;
};

/** Non-owning capture job describing the windows and ``.png`` outputs for one capture session.
 * All referenced ``QQuickWindow`` objects are owned by the caller and must outlive the session. */
struct ScreenshotCapturePlan {
  /** Main application window; required when ``composite_output_path`` is non-empty. */
  QPointer<QQuickWindow> main_window;
  /** Floating DJ overlay window; required for both composite and overlay-only captures. */
  QPointer<QQuickWindow> overlay_window;
  /** Destination ``.png`` path for the composite (main + overlay on ``#000000``) screenshot. */
  QString composite_output_path;
  /** Optional destination ``.png`` path for a standalone overlay-only screenshot. */
  QString overlay_output_path;
  /** Outer margin in pixels around the composited windows on the black canvas. */
  int canvas_padding{32};
  /** Horizontal gap in pixels between the main window and the overlay window. */
  int canvas_gap{32};
};

/** Parse ``beatglass-desktop`` CLI arguments (``args[0]`` is the executable name).
 * Pure function with no I/O or global state; malformed flags populate ``DesktopCliOptions::error``. */
DesktopCliOptions parse_desktop_cli(const QStringList& args);

/** Return human-readable usage text for ``beatglass-desktop``. */
QString desktop_cli_usage(const QString& program_name = QStringLiteral("beatglass-desktop"));

/** Probe the active process environment, standard paths, OS family, and terminal state.
 * Must be called after ``QGuiApplication`` is constructed when relying on Qt standard paths. */
ScreenshotEnvironment capture_runtime_environment();

/** Return true when ``dir_path`` is a safe shell working directory rather than ``/`` or an app bundle root. */
bool is_usable_shell_cwd(const QString& dir_path);

/** Format a timestamped ``.png`` filename for composite or standalone overlay screenshots. */
QString default_screenshot_filename(const QDateTime& timestamp, bool is_overlay_only = false);

/** Resolve an explicit or default ``.png`` screenshot destination path and create missing parent directories.
 * Appends ``.png`` when an explicit filename has no extension; rejects explicit non-``.png`` extensions
 * with ``ok == false`` and a diagnostic error. */
ResolvedScreenshotPath resolve_screenshot_path(const QString& explicit_path,
                                               const ScreenshotEnvironment& env,
                                               bool is_overlay_only = false);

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

/** GUI-thread coordinator that waits for target ``QQuickWindow`` frames, composites/grabs PNGs, and reports completion.
 * Does not own the target windows; ``start()`` and all signals execute on the GUI thread. */
class ScreenshotCaptureSession final : public QObject {
  Q_OBJECT
public:
  /** Construct a capture session for ``plan``.
   * ``settle_ms`` delays slightly after ``frameSwapped`` so QML layout polish completes;
   * ``fallback_timeout_ms`` bounds waiting when offscreen or throttled backends omit ``frameSwapped``. */
  explicit ScreenshotCaptureSession(ScreenshotCapturePlan plan,
                                    int settle_ms = 50,
                                    int fallback_timeout_ms = 500,
                                    QObject* parent = nullptr);
  /** Destroy the capture session and release buffered images. */
  ~ScreenshotCaptureSession() override;

  /** Begin observing target windows and schedule frame capture on the GUI thread. */
  void start();

signals:
  /** Emitted once after all planned captures and PNG writes have succeeded or failed. */
  void finished(bool ok, const QStringList& saved_paths, const QString& error);

private:
  struct WindowCaptureState {
    QPointer<QQuickWindow> window;
    QString label;
    bool required{false};
    bool captured{false};
    bool frame_seen{false};
    QTimer* settle_timer{nullptr};
    QTimer* fallback_timer{nullptr};
    QImage* grabbed{nullptr};
  };

  void armWindow(WindowCaptureState& state);
  void captureWindow(WindowCaptureState& state);
  void finalizeIfReady();

  ScreenshotCapturePlan plan_;
  WindowCaptureState main_state_;
  WindowCaptureState overlay_state_;
  QString first_error_;
  int settle_ms_{50};
  int fallback_timeout_ms_{500};
  bool started_{false};
  bool finished_{false};
};
} // namespace beatglass::desktop
