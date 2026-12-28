#include "screenshot_cli.hpp"
#include "platform/tty.hpp"
#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QOperatingSystemVersion>
#include <QPainter>
#include <QProcessEnvironment>
#include <QQuickWindow>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <algorithm>
#include <utility>

namespace beatglass::desktop {
namespace {
bool is_option_token(const QString& token) {
  return token.startsWith(QStringLiteral("--")) || token == QStringLiteral("-h");
}

bool default_is_existing_dir(const QString& path) {
  if (path.isEmpty()) return false;
  const QFileInfo info(path);
  return info.exists() && info.isDir();
}

bool default_ensure_dir_exists(const QString& dir_path) {
  if (dir_path.isEmpty()) return false;
  QDir dir(dir_path);
  return dir.exists() || dir.mkpath(QStringLiteral("."));
}

bool default_is_dir_writable(const QString& dir_path) {
  if (!default_is_existing_dir(dir_path)) return false;
  QTemporaryFile probe(QDir(dir_path).filePath(QStringLiteral(".beatglass-write-probe-XXXXXX")));
  probe.setAutoRemove(true);
  return probe.open();
}

bool detect_shell_environment() {
  const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
  auto has_non_empty = [&env](const QString& key) {
    return env.contains(key) && !env.value(key).trimmed().isEmpty();
  };
  if (has_non_empty(QStringLiteral("SHLVL")) || has_non_empty(QStringLiteral("PWD")) ||
      has_non_empty(QStringLiteral("PROMPT")) || has_non_empty(QStringLiteral("WT_SESSION")) ||
      has_non_empty(QStringLiteral("TERM_PROGRAM"))) {
    return true;
  }
  const QString term = env.value(QStringLiteral("TERM")).trimmed();
  return !term.isEmpty() && term.compare(QStringLiteral("dumb"), Qt::CaseInsensitive) != 0;
}

ScreenshotPlatform detect_platform() {
  switch (QOperatingSystemVersion::currentType()) {
    case QOperatingSystemVersion::Windows:
      return ScreenshotPlatform::Windows;
    case QOperatingSystemVersion::MacOS:
      return ScreenshotPlatform::MacOS;
    default:
      // Qt reports Unknown on Linux/BSD desktop platforms.
      return ScreenshotPlatform::Linux;
  }
}

bool is_windows_drive_root(const QString& normalized) {
  if (normalized.size() == 2 && normalized.at(0).isLetter() && normalized.at(1) == QLatin1Char(':')) {
    return true;
  }
  if (normalized.size() == 3 && normalized.at(0).isLetter() && normalized.at(1) == QLatin1Char(':') &&
      normalized.at(2) == QLatin1Char('/')) {
    return true;
  }
  return false;
}

bool is_app_bundle_path(const QString& normalized) {
  const QStringList parts = normalized.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  for (const QString& part : parts) {
    if (part.endsWith(QStringLiteral(".app"), Qt::CaseInsensitive)) {
      return true;
    }
  }
  return false;
}

QString join_path_clean(const QString& base, const QString& child) {
  if (base.isEmpty()) return QDir::cleanPath(child);
  return QDir::cleanPath(QDir(base).filePath(child));
}

bool has_trailing_separator(const QString& path) {
  return path.endsWith(QLatin1Char('/')) || path.endsWith(QLatin1Char('\\'));
}

bool has_png_extension(const QString& path) {
  const QString name = QFileInfo(path).fileName();
  const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
  if (dot <= 0) return false;
  return name.mid(dot).compare(QStringLiteral(".png"), Qt::CaseInsensitive) == 0;
}

bool enforce_png_extension(QString& path, QString* error) {
  const QString name = QFileInfo(path).fileName();
  if (name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral("..")) {
    if (error) *error = QStringLiteral("Invalid screenshot filename: %1").arg(path);
    return false;
  }
  const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
  if (dot <= 0) {
    path.append(QStringLiteral(".png"));
    return true;
  }
  const QString ext = name.mid(dot);
  if (ext.compare(QStringLiteral(".png"), Qt::CaseInsensitive) == 0) {
    return true;
  }
  if (error) {
    *error = QStringLiteral("Unsupported screenshot format '%1': only .png files are supported").arg(ext);
  }
  return false;
}

QStringList os_default_screenshot_dirs(const ScreenshotEnvironment& env) {
  QStringList candidates;
  const QString pictures_screenshots =
      env.pictures_dir.isEmpty() ? QString{} : join_path_clean(env.pictures_dir, QStringLiteral("Screenshots"));

  switch (env.platform) {
    case ScreenshotPlatform::MacOS:
      if (!pictures_screenshots.isEmpty()) candidates.append(pictures_screenshots);
      if (!env.desktop_dir.isEmpty()) candidates.append(QDir::cleanPath(env.desktop_dir));
      if (!env.pictures_dir.isEmpty()) candidates.append(QDir::cleanPath(env.pictures_dir));
      if (!env.home_dir.isEmpty()) candidates.append(QDir::cleanPath(env.home_dir));
      if (!env.temp_dir.isEmpty()) candidates.append(QDir::cleanPath(env.temp_dir));
      break;
    case ScreenshotPlatform::Windows:
    case ScreenshotPlatform::Linux:
    case ScreenshotPlatform::Other:
      if (!pictures_screenshots.isEmpty()) candidates.append(pictures_screenshots);
      if (!env.pictures_dir.isEmpty()) candidates.append(QDir::cleanPath(env.pictures_dir));
      if (!env.home_dir.isEmpty()) candidates.append(QDir::cleanPath(env.home_dir));
      if (!env.temp_dir.isEmpty()) candidates.append(QDir::cleanPath(env.temp_dir));
      break;
  }
  return candidates;
}
} // namespace

DesktopCliOptions parse_desktop_cli(const QStringList& args) {
  DesktopCliOptions opts;
  const QString database_prefix = QStringLiteral("--database=");
  const QString screenshot_prefix = QStringLiteral("--screenshot=");
  const QString overlay_prefix = QStringLiteral("--screenshot-overlay=");

  for (qsizetype i = 1; i < args.size(); ++i) {
    const QString& arg = args.at(i);
    if (arg == QStringLiteral("--")) {
      break;
    }
    if (arg == QStringLiteral("--help") || arg == QStringLiteral("-h")) {
      opts.show_help = true;
      continue;
    }
    if (arg == QStringLiteral("--database")) {
      if (i + 1 < args.size()) {
        const QString& value = args.at(++i);
        if (opts.database_path.isEmpty()) {
          opts.database_path = value;
        }
      }
      continue;
    }
    if (arg.startsWith(database_prefix)) {
      if (opts.database_path.isEmpty()) {
        opts.database_path = arg.mid(database_prefix.size());
      }
      continue;
    }
    if (arg == QStringLiteral("--screenshot")) {
      opts.main_screenshot.enabled = true;
      if (i + 1 < args.size() && !args.at(i + 1).isEmpty() && !is_option_token(args.at(i + 1))) {
        opts.main_screenshot.explicit_path = args.at(++i);
      }
      continue;
    }
    if (arg.startsWith(screenshot_prefix)) {
      const QString value = arg.mid(screenshot_prefix.size());
      if (value.isEmpty()) {
        opts.error = QStringLiteral("--screenshot= requires a non-empty file or directory path");
        return opts;
      }
      opts.main_screenshot.enabled = true;
      opts.main_screenshot.explicit_path = value;
      continue;
    }
    if (arg == QStringLiteral("--screenshot-overlay")) {
      opts.overlay_screenshot.enabled = true;
      if (i + 1 < args.size() && !args.at(i + 1).isEmpty() && !is_option_token(args.at(i + 1))) {
        opts.overlay_screenshot.explicit_path = args.at(++i);
      }
      continue;
    }
    if (arg.startsWith(overlay_prefix)) {
      const QString value = arg.mid(overlay_prefix.size());
      if (value.isEmpty()) {
        opts.error = QStringLiteral("--screenshot-overlay= requires a non-empty file or directory path");
        return opts;
      }
      opts.overlay_screenshot.enabled = true;
      opts.overlay_screenshot.explicit_path = value;
      continue;
    }
  }
  return opts;
}

QString desktop_cli_usage(const QString& program_name) {
  const QString prog = program_name.isEmpty() ? QStringLiteral("beatglass-desktop") : program_name;
  return QStringLiteral(
             "Usage: %1 [--help] [--database <path>] [--screenshot [<path>]] "
             "[--screenshot-overlay [<path>]] [Qt options...]\n"
             "\n"
             "Options:\n"
             "  -h, --help                     Print this help message and exit.\n"
             "  --database <path>              Select the SQLite storage path (first occurrence wins).\n"
             "  --screenshot [<path>]          Capture both the main window and DJ overlay window composited\n"
             "                                 side-by-side on a solid black (#000000) PNG, print the saved\n"
             "                                 path, and exit. Also accepts --screenshot=<path>. Only .png\n"
             "                                 output is supported (.png is appended when no extension is\n"
             "                                 given). Defaults to the current working directory when invoked\n"
             "                                 from a shell, or to the OS screenshots directory otherwise.\n"
             "  --screenshot-overlay [<path>]  Show and capture only the DJ overlay window as PNG, print the\n"
             "                                 saved path, and exit. Accepts the same optional .png path forms\n"
             "                                 as --screenshot and may be combined with --screenshot.\n")
      .arg(prog);
}

ScreenshotEnvironment capture_runtime_environment() {
  ScreenshotEnvironment env;
  env.is_tty = beatglass::platform::is_standard_io_tty();
  env.has_shell_env = detect_shell_environment();
  env.current_dir = QDir::currentPath();
  env.pictures_dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
  env.desktop_dir = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
  env.home_dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
  env.temp_dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
  env.platform = detect_platform();
  env.timestamp = QDateTime::currentDateTime();
  env.is_existing_dir = default_is_existing_dir;
  env.is_dir_writable = default_is_dir_writable;
  env.ensure_dir_exists = default_ensure_dir_exists;
  return env;
}

bool is_usable_shell_cwd(const QString& dir_path) {
  if (dir_path.trimmed().isEmpty()) return false;
  QString normalized = dir_path;
  normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
  normalized = QDir::cleanPath(normalized);
  if (normalized.isEmpty() || normalized == QStringLiteral("/") || normalized == QStringLiteral("//")) {
    return false;
  }
  if (is_windows_drive_root(normalized) || QDir(normalized).isRoot()) {
    return false;
  }
  if (is_app_bundle_path(normalized)) {
    return false;
  }
  return true;
}

QString default_screenshot_filename(const QDateTime& timestamp, bool is_overlay_only) {
  const QDateTime dt = timestamp.isValid() ? timestamp : QDateTime::currentDateTime();
  const QString stamp = dt.toString(QStringLiteral("yyyyMMdd-HHmmss"));
  return is_overlay_only ? QStringLiteral("beatglass-overlay-screenshot-%1.png").arg(stamp)
                         : QStringLiteral("beatglass-screenshot-%1.png").arg(stamp);
}

ResolvedScreenshotPath resolve_screenshot_path(const QString& explicit_path,
                                               const ScreenshotEnvironment& env,
                                               bool is_overlay_only) {
  const auto is_existing_dir =
      env.is_existing_dir ? env.is_existing_dir : std::function<bool(const QString&)>(default_is_existing_dir);
  const auto is_dir_writable =
      env.is_dir_writable ? env.is_dir_writable : std::function<bool(const QString&)>(default_is_dir_writable);
  const auto ensure_dir_exists =
      env.ensure_dir_exists ? env.ensure_dir_exists : std::function<bool(const QString&)>(default_ensure_dir_exists);

  const QString filename = default_screenshot_filename(env.timestamp, is_overlay_only);

  if (!explicit_path.isEmpty()) {
    const bool explicit_dir_hint = has_trailing_separator(explicit_path);
    const QFileInfo raw_info(explicit_path);
    QString resolved = raw_info.isAbsolute()
                           ? QDir::cleanPath(explicit_path)
                           : join_path_clean(env.current_dir.isEmpty() ? QDir::currentPath() : env.current_dir,
                                             explicit_path);

    if (explicit_dir_hint || is_existing_dir(resolved)) {
      if (!ensure_dir_exists(resolved)) {
        return {false, {}, QStringLiteral("Failed to create screenshot directory: %1").arg(resolved)};
      }
      return {true, join_path_clean(resolved, filename), {}};
    }

    QString format_error;
    if (!enforce_png_extension(resolved, &format_error)) {
      return {false, {}, format_error};
    }

    const QString parent_dir = QFileInfo(resolved).absolutePath();
    if (!parent_dir.isEmpty() && !ensure_dir_exists(parent_dir)) {
      return {false, {}, QStringLiteral("Failed to create parent directory: %1").arg(parent_dir)};
    }
    return {true, resolved, {}};
  }

  const bool from_shell = env.is_tty || env.has_shell_env;
  if (from_shell && is_usable_shell_cwd(env.current_dir)) {
    const QString cleaned_cwd = QDir::cleanPath(env.current_dir);
    if (is_dir_writable(cleaned_cwd)) {
      return {true, join_path_clean(cleaned_cwd, filename), {}};
    }
  }

  for (const QString& candidate : os_default_screenshot_dirs(env)) {
    if (candidate.isEmpty()) continue;
    if (ensure_dir_exists(candidate) && is_dir_writable(candidate)) {
      return {true, join_path_clean(candidate, filename), {}};
    }
  }

  return {false, {}, QStringLiteral("No writable directory available for saving screenshot")};
}

QImage compose_screenshot_canvas(const QImage& main_image,
                                 const QImage& overlay_image,
                                 int padding,
                                 int gap) {
  if (main_image.isNull() || main_image.width() <= 0 || main_image.height() <= 0 ||
      overlay_image.isNull() || overlay_image.width() <= 0 || overlay_image.height() <= 0) {
    return QImage{};
  }

  const int p = std::max(0, padding);
  const int g = std::max(0, gap);

  QImage main_norm = main_image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
  QImage overlay_norm = overlay_image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
  main_norm.setDevicePixelRatio(1.0);
  overlay_norm.setDevicePixelRatio(1.0);

  const int content_height = std::max(main_norm.height(), overlay_norm.height());
  const int canvas_width = p + main_norm.width() + g + overlay_norm.width() + p;
  const int canvas_height = p + content_height + p;

  QImage canvas(canvas_width, canvas_height, QImage::Format_ARGB32_Premultiplied);
  canvas.setDevicePixelRatio(1.0);
  canvas.fill(QColor(0, 0, 0, 255));

  QPainter painter(&canvas);
  painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
  const int main_x = p;
  const int main_y = p + (content_height - main_norm.height()) / 2;
  const int overlay_x = p + main_norm.width() + g;
  const int overlay_y = p + (content_height - overlay_norm.height()) / 2;
  painter.drawImage(main_x, main_y, main_norm);
  painter.drawImage(overlay_x, overlay_y, overlay_norm);
  painter.end();

  return canvas;
}

bool save_screenshot_image(const QImage& image, const QString& path, QString* error) {
  if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
    if (error) *error = QStringLiteral("Captured screenshot image is empty");
    return false;
  }
  if (path.isEmpty()) {
    if (error) *error = QStringLiteral("Screenshot destination path is empty");
    return false;
  }
  if (!has_png_extension(path)) {
    if (error) {
      *error = QStringLiteral("Unsupported screenshot path '%1': only .png files are supported").arg(path);
    }
    return false;
  }
  const QString parent = QFileInfo(path).absolutePath();
  if (!parent.isEmpty() && !default_ensure_dir_exists(parent)) {
    if (error) *error = QStringLiteral("Failed to create parent directory: %1").arg(parent);
    return false;
  }
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly)) {
    if (error) {
      *error = QStringLiteral("Failed to open %1 for writing: %2").arg(path, file.errorString());
    }
    return false;
  }
  if (!image.save(&file, "PNG")) {
    file.cancelWriting();
    if (error) *error = QStringLiteral("Failed to encode PNG screenshot for %1").arg(path);
    return false;
  }
  if (!file.commit()) {
    if (error) {
      *error = QStringLiteral("Failed to commit screenshot %1: %2").arg(path, file.errorString());
    }
    return false;
  }
  return true;
}

ScreenshotCaptureSession::ScreenshotCaptureSession(ScreenshotCapturePlan plan,
                                                   int settle_ms,
                                                   int fallback_timeout_ms,
                                                   QObject* parent)
    : QObject(parent),
      plan_(std::move(plan)),
      settle_ms_(std::max(0, settle_ms)),
      fallback_timeout_ms_(std::max(1, fallback_timeout_ms)) {
  main_state_.window = plan_.main_window;
  main_state_.label = QStringLiteral("main");
  main_state_.required = !plan_.composite_output_path.isEmpty();

  overlay_state_.window = plan_.overlay_window;
  overlay_state_.label = QStringLiteral("overlay");
  overlay_state_.required = !plan_.composite_output_path.isEmpty() || !plan_.overlay_output_path.isEmpty();
}

ScreenshotCaptureSession::~ScreenshotCaptureSession() {
  delete main_state_.grabbed;
  delete overlay_state_.grabbed;
}

void ScreenshotCaptureSession::start() {
  if (started_) return;
  started_ = true;

  if (plan_.composite_output_path.isEmpty() && plan_.overlay_output_path.isEmpty()) {
    finished_ = true;
    emit finished(false, {}, QStringLiteral("No screenshot outputs configured"));
    return;
  }

  if (main_state_.required) armWindow(main_state_);
  if (overlay_state_.required) armWindow(overlay_state_);

  finalizeIfReady();
}

void ScreenshotCaptureSession::armWindow(WindowCaptureState& state) {
  if (!state.window) {
    state.captured = true;
    if (first_error_.isEmpty()) {
      first_error_ = QStringLiteral("Screenshot target window '%1' is unavailable").arg(state.label);
    }
    return;
  }

  state.settle_timer = new QTimer(this);
  state.settle_timer->setSingleShot(true);
  state.settle_timer->setInterval(settle_ms_);
  connect(state.settle_timer, &QTimer::timeout, this, [this, &state] { captureWindow(state); });

  state.fallback_timer = new QTimer(this);
  state.fallback_timer->setSingleShot(true);
  state.fallback_timer->setInterval(fallback_timeout_ms_);
  connect(state.fallback_timer, &QTimer::timeout, this, [this, &state] { captureWindow(state); });

  // QQuickWindow::frameSwapped may be emitted from the render thread, so queue onto the GUI thread.
  connect(state.window, &QQuickWindow::frameSwapped, this,
          [&state] {
            if (state.captured || state.frame_seen) return;
            state.frame_seen = true;
            if (state.fallback_timer) state.fallback_timer->stop();
            if (state.settle_timer) state.settle_timer->start();
          },
          Qt::QueuedConnection);

  state.fallback_timer->start();
  state.window->requestUpdate();
}

void ScreenshotCaptureSession::captureWindow(WindowCaptureState& state) {
  if (finished_ || state.captured) return;
  state.captured = true;

  if (state.settle_timer) state.settle_timer->stop();
  if (state.fallback_timer) state.fallback_timer->stop();

  if (!state.window) {
    if (first_error_.isEmpty()) {
      first_error_ = QStringLiteral("Screenshot target window '%1' closed before capture").arg(state.label);
    }
    finalizeIfReady();
    return;
  }

  const QImage image = state.window->grabWindow();
  if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
    if (first_error_.isEmpty()) {
      first_error_ = QStringLiteral("Captured screenshot image for '%1' is empty").arg(state.label);
    }
  } else {
    delete state.grabbed;
    state.grabbed = new QImage(image);
  }
  finalizeIfReady();
}

void ScreenshotCaptureSession::finalizeIfReady() {
  if (finished_) return;
  if (main_state_.required && !main_state_.captured) return;
  if (overlay_state_.required && !overlay_state_.captured) return;

  finished_ = true;
  QStringList saved_paths;

  if (first_error_.isEmpty() && !plan_.composite_output_path.isEmpty()) {
    const QImage composite = compose_screenshot_canvas(
        main_state_.grabbed ? *main_state_.grabbed : QImage{},
        overlay_state_.grabbed ? *overlay_state_.grabbed : QImage{},
        plan_.canvas_padding, plan_.canvas_gap);
    QString save_error;
    if (!save_screenshot_image(composite, plan_.composite_output_path, &save_error)) {
      first_error_ = save_error;
    } else {
      saved_paths.append(plan_.composite_output_path);
    }
  }

  if (first_error_.isEmpty() && !plan_.overlay_output_path.isEmpty()) {
    QString save_error;
    if (!save_screenshot_image(overlay_state_.grabbed ? *overlay_state_.grabbed : QImage{},
                               plan_.overlay_output_path, &save_error)) {
      first_error_ = save_error;
    } else {
      saved_paths.append(plan_.overlay_output_path);
    }
  }

  emit finished(first_error_.isEmpty(), saved_paths, first_error_);
}
} // namespace beatglass::desktop
