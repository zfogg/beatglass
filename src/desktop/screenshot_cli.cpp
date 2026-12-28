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
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <algorithm>
#include <limits>
#include <utility>

namespace beatglass::desktop {
namespace {
constexpr std::int64_t kNsPerSecond = 1'000'000'000LL;
constexpr std::int64_t kNsPerMinute = 60LL * kNsPerSecond;
constexpr std::int64_t kNsPerMillisecond = 1'000'000LL;
constexpr std::int64_t kMaxTimerChunkMs = 60'000LL;

bool is_ascii_digit(QChar c) noexcept {
  return c.unicode() >= u'0' && c.unicode() <= u'9';
}

bool is_option_token(const QString& token) {
  return token.startsWith(QStringLiteral("--")) || token == QStringLiteral("-h");
}

bool matches_delay_shape(const QString& token) {
  // Match ^\d+:\d{2}\.\d{1,9}$ and do not treat filenames ending in .png as delays.
  if (token.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive)) return false;
  const qsizetype colon = token.indexOf(QLatin1Char(':'));
  if (colon < 1) return false;
  const qsizetype dot = token.indexOf(QLatin1Char('.'), colon + 1);
  if (dot != colon + 3) return false;
  const qsizetype frac_len = token.size() - dot - 1;
  if (frac_len < 1 || frac_len > 9) return false;

  for (qsizetype i = 0; i < colon; ++i) {
    if (!is_ascii_digit(token.at(i))) return false;
  }
  for (qsizetype i = colon + 1; i < dot; ++i) {
    if (!is_ascii_digit(token.at(i))) return false;
  }
  for (qsizetype i = dot + 1; i < token.size(); ++i) {
    if (!is_ascii_digit(token.at(i))) return false;
  }
  return true;
}

QString format_delay_filename_tag(std::int64_t delay_ns) {
  const std::int64_t clamped = std::max<std::int64_t>(0, delay_ns);
  const std::int64_t minutes = clamped / kNsPerMinute;
  const std::int64_t seconds = (clamped % kNsPerMinute) / kNsPerSecond;
  const std::int64_t nanos = clamped % kNsPerSecond;
  QString frac = QString::number(nanos).rightJustified(9, QLatin1Char('0'));
  while (frac.size() > 2 && frac.endsWith(QLatin1Char('0'))) {
    frac.chop(1);
  }
  return QStringLiteral("%1m%2.%3s")
      .arg(minutes, 2, 10, QLatin1Char('0'))
      .arg(seconds, 2, 10, QLatin1Char('0'))
      .arg(frac);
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

QString canonical_dedupe_key(const QString& resolved_path, ScreenshotPlatform platform) {
  QString cleaned = QDir::cleanPath(resolved_path);
  const QFileInfo info(cleaned);
  const QString parent_canonical = QFileInfo(info.absolutePath()).canonicalFilePath();
  if (!parent_canonical.isEmpty() && !info.fileName().isEmpty()) {
    cleaned = join_path_clean(parent_canonical, info.fileName());
  }
  if (platform == ScreenshotPlatform::Windows) {
    cleaned.replace(QLatin1Char('\\'), QLatin1Char('/'));
    cleaned = cleaned.toLower();
  }
  return cleaned;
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

ResolvedScreenshotPath resolve_path_internal(const QString& explicit_path,
                                             const ScreenshotEnvironment& env,
                                             bool is_overlay_only,
                                             const QString& delay_tag,
                                             bool create_dirs) {
  const auto is_existing_dir =
      env.is_existing_dir ? env.is_existing_dir : std::function<bool(const QString&)>(default_is_existing_dir);
  const auto is_dir_writable =
      env.is_dir_writable ? env.is_dir_writable : std::function<bool(const QString&)>(default_is_dir_writable);
  const auto ensure_dir_exists =
      env.ensure_dir_exists ? env.ensure_dir_exists : std::function<bool(const QString&)>(default_ensure_dir_exists);

  const QString filename = default_screenshot_filename(env.timestamp, is_overlay_only, delay_tag);

  if (!explicit_path.isEmpty()) {
    const bool explicit_dir_hint = has_trailing_separator(explicit_path);
    const QFileInfo raw_info(explicit_path);
    QString resolved = raw_info.isAbsolute()
                           ? QDir::cleanPath(explicit_path)
                           : join_path_clean(env.current_dir.isEmpty() ? QDir::currentPath() : env.current_dir,
                                             explicit_path);

    if (explicit_dir_hint || is_existing_dir(resolved)) {
      if (create_dirs && !ensure_dir_exists(resolved)) {
        return {false, {}, QStringLiteral("Failed to create screenshot directory: %1").arg(resolved)};
      }
      return {true, join_path_clean(resolved, filename), {}};
    }

    QString format_error;
    if (!enforce_png_extension(resolved, &format_error)) {
      return {false, {}, format_error};
    }

    if (create_dirs) {
      const QString parent_dir = QFileInfo(resolved).absolutePath();
      if (!parent_dir.isEmpty() && !ensure_dir_exists(parent_dir)) {
        return {false, {}, QStringLiteral("Failed to create parent directory: %1").arg(parent_dir)};
      }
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
} // namespace

bool parse_screenshot_delay_ns(const QString& text, std::int64_t* delay_ns_out, QString* error) {
  auto fail = [error, &text](const QString& reason) {
    if (error) {
      *error = QStringLiteral("Invalid screenshot delay '%1': %2 (expected MM:SS.F, e.g. 00:01.50)")
                   .arg(text, reason);
    }
    return false;
  };

  if (text.isEmpty()) return fail(QStringLiteral("delay is empty"));

  const qsizetype colon = text.indexOf(QLatin1Char(':'));
  if (colon < 1) return fail(QStringLiteral("missing minutes before ':'"));

  const qsizetype dot = text.indexOf(QLatin1Char('.'), colon + 1);
  if (dot < 0) return fail(QStringLiteral("missing fractional seconds after '.'"));
  if (dot != colon + 3) return fail(QStringLiteral("seconds must be exactly two digits (00-59)"));

  const qsizetype frac_len = text.size() - dot - 1;
  if (frac_len < 1 || frac_len > 9) {
    return fail(QStringLiteral("fractional seconds must have 1 to 9 digits"));
  }

  std::int64_t minutes = 0;
  constexpr std::int64_t kMaxMinutes = (std::numeric_limits<std::int64_t>::max() - kNsPerMinute) / kNsPerMinute;
  for (qsizetype i = 0; i < colon; ++i) {
    if (!is_ascii_digit(text.at(i))) return fail(QStringLiteral("minutes must contain only ASCII digits"));
    const int digit = text.at(i).unicode() - u'0';
    if (minutes > (kMaxMinutes - digit) / 10) {
      return fail(QStringLiteral("delay overflows supported nanosecond range"));
    }
    minutes = minutes * 10 + digit;
  }

  if (!is_ascii_digit(text.at(colon + 1)) || !is_ascii_digit(text.at(colon + 2))) {
    return fail(QStringLiteral("seconds must contain only ASCII digits"));
  }
  const int seconds = (text.at(colon + 1).unicode() - u'0') * 10 + (text.at(colon + 2).unicode() - u'0');
  if (seconds >= 60) return fail(QStringLiteral("seconds must be between 00 and 59"));

  std::int64_t nanos = 0;
  for (qsizetype i = dot + 1; i < text.size(); ++i) {
    if (!is_ascii_digit(text.at(i))) {
      return fail(QStringLiteral("fractional seconds must contain only ASCII digits"));
    }
    nanos = nanos * 10 + (text.at(i).unicode() - u'0');
  }
  for (qsizetype pad = frac_len; pad < 9; ++pad) {
    nanos *= 10;
  }

  const std::int64_t total_ns = minutes * kNsPerMinute + static_cast<std::int64_t>(seconds) * kNsPerSecond + nanos;
  if (delay_ns_out) *delay_ns_out = total_ns;
  return true;
}

QString format_screenshot_delay(std::int64_t delay_ns) {
  const std::int64_t clamped = std::max<std::int64_t>(0, delay_ns);
  const std::int64_t minutes = clamped / kNsPerMinute;
  const std::int64_t seconds = (clamped % kNsPerMinute) / kNsPerSecond;
  const std::int64_t nanos = clamped % kNsPerSecond;
  QString frac = QString::number(nanos).rightJustified(9, QLatin1Char('0'));
  while (frac.size() > 2 && frac.endsWith(QLatin1Char('0'))) {
    frac.chop(1);
  }
  return QStringLiteral("%1:%2.%3")
      .arg(minutes, 2, 10, QLatin1Char('0'))
      .arg(seconds, 2, 10, QLatin1Char('0'))
      .arg(frac);
}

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
      ScreenshotRequest req;
      req.enabled = true;

      const bool has_t1 = (i + 1 < args.size()) && !args.at(i + 1).isEmpty() && !is_option_token(args.at(i + 1));
      const bool has_t2 =
          has_t1 && (i + 2 < args.size()) && !args.at(i + 2).isEmpty() && !is_option_token(args.at(i + 2));

      if (has_t2) {
        req.explicit_path = args.at(++i);
        const QString delay_token = args.at(++i);
        QString delay_error;
        if (!parse_screenshot_delay_ns(delay_token, &req.delay_ns, &delay_error)) {
          opts.error = delay_error;
          return opts;
        }
        req.has_delay = true;
      } else if (has_t1) {
        const QString t1 = args.at(++i);
        if (matches_delay_shape(t1)) {
          QString delay_error;
          if (!parse_screenshot_delay_ns(t1, &req.delay_ns, &delay_error)) {
            opts.error = delay_error;
            return opts;
          }
          req.has_delay = true;
        } else {
          req.explicit_path = t1;
        }
      }

      opts.screenshots.push_back(std::move(req));
      continue;
    }
    if (arg.startsWith(screenshot_prefix)) {
      const QString value = arg.mid(screenshot_prefix.size());
      if (value.isEmpty()) {
        opts.error = QStringLiteral("--screenshot= requires a non-empty file or directory path");
        return opts;
      }
      ScreenshotRequest req;
      req.enabled = true;
      req.explicit_path = value;

      if (i + 1 < args.size() && !args.at(i + 1).isEmpty() && !is_option_token(args.at(i + 1))) {
        const QString delay_token = args.at(++i);
        QString delay_error;
        if (!parse_screenshot_delay_ns(delay_token, &req.delay_ns, &delay_error)) {
          opts.error = delay_error;
          return opts;
        }
        req.has_delay = true;
      }

      opts.screenshots.push_back(std::move(req));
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
             "Usage: %1 [--help] [--database <path>] [--screenshot [<path>] [<MM:SS.F>]]... "
             "[--screenshot-overlay [<path>]] [Qt options...]\n"
             "\n"
             "Options:\n"
             "  -h, --help                     Print this help message and exit.\n"
             "  --database <path>              Select the SQLite storage path (first occurrence wins).\n"
             "  --screenshot [<path>] [<MM:SS.F>]\n"
             "                                 Capture both the main window and DJ overlay window composited\n"
             "                                 side-by-side on a solid black (#000000) PNG, print each saved\n"
             "                                 path, and exit. May be repeated with unique output paths and\n"
             "                                 unique MM:SS.F delays (minutes:seconds.fractional-seconds, 1-9\n"
             "                                 digits, e.g. 00:00.00 or 00:02.50). Also accepts\n"
             "                                 --screenshot=<path> [<MM:SS.F>] and --screenshot <MM:SS.F>.\n"
             "                                 Only .png output is supported (.png is appended when omitted).\n"
             "                                 Defaults to the current working directory when invoked from a\n"
             "                                 shell, or to the OS screenshots directory otherwise.\n"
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

QString default_screenshot_filename(const QDateTime& timestamp,
                                    bool is_overlay_only,
                                    const QString& delay_tag) {
  const QDateTime dt = timestamp.isValid() ? timestamp : QDateTime::currentDateTime();
  const QString stamp = dt.toString(QStringLiteral("yyyyMMdd-HHmmss"));
  const QString stem = is_overlay_only ? QStringLiteral("beatglass-overlay-screenshot-%1").arg(stamp)
                                       : QStringLiteral("beatglass-screenshot-%1").arg(stamp);
  if (delay_tag.isEmpty()) {
    return stem + QStringLiteral(".png");
  }
  return QStringLiteral("%1-%2.png").arg(stem, delay_tag);
}

ResolvedScreenshotPath resolve_screenshot_path(const QString& explicit_path,
                                               const ScreenshotEnvironment& env,
                                               bool is_overlay_only,
                                               const QString& delay_tag) {
  return resolve_path_internal(explicit_path, env, is_overlay_only, delay_tag, true);
}

ResolvedScreenshotSchedule resolve_screenshot_schedule(const DesktopCliOptions& cli,
                                                       const ScreenshotEnvironment& env) {
  ResolvedScreenshotSchedule schedule;
  if (!cli.error.isEmpty()) {
    schedule.error = cli.error;
    return schedule;
  }

  const bool multi_shot = cli.screenshots.size() > 1;
  QSet<std::int64_t> seen_delays;
  QSet<QString> seen_paths;

  struct PendingShot {
    QString explicit_path;
    QString delay_tag;
    QString resolved_path;
    std::int64_t delay_ns{0};
  };
  std::vector<PendingShot> pending;
  pending.reserve(cli.screenshots.size());

  // Pass 1: Validate unique delays, .png formats, and unique canonical output paths before creating directories.
  for (const auto& req : cli.screenshots) {
    if (seen_delays.contains(req.delay_ns)) {
      schedule.error = QStringLiteral("Duplicate screenshot delay %1: each --screenshot must specify a unique delay")
                           .arg(format_screenshot_delay(req.delay_ns));
      return schedule;
    }
    seen_delays.insert(req.delay_ns);

    const QString delay_tag = (multi_shot || req.delay_ns > 0) ? format_delay_filename_tag(req.delay_ns) : QString{};
    const auto dry = resolve_path_internal(req.explicit_path, env, false, delay_tag, false);
    if (!dry.ok) {
      schedule.error = dry.error;
      return schedule;
    }

    const QString dedupe_key = canonical_dedupe_key(dry.path, env.platform);
    if (seen_paths.contains(dedupe_key)) {
      schedule.error =
          QStringLiteral("Duplicate screenshot output path '%1': each --screenshot must resolve to a unique file")
              .arg(dry.path);
      return schedule;
    }
    seen_paths.insert(dedupe_key);

    pending.push_back({req.explicit_path, delay_tag, dry.path, req.delay_ns});
  }

  if (cli.overlay_screenshot.enabled) {
    const auto dry = resolve_path_internal(cli.overlay_screenshot.explicit_path, env, true, {}, false);
    if (!dry.ok) {
      schedule.error = dry.error;
      return schedule;
    }
    const QString dedupe_key = canonical_dedupe_key(dry.path, env.platform);
    if (seen_paths.contains(dedupe_key)) {
      schedule.error =
          QStringLiteral("Duplicate screenshot output path '%1': overlay screenshot collides with another output")
              .arg(dry.path);
      return schedule;
    }
    seen_paths.insert(dedupe_key);
    schedule.overlay_output_path = dry.path;
  }

  // Pass 2: Ensure destination directories exist now that all paths and delays passed validation.
  schedule.shots.reserve(pending.size());
  for (const auto& item : pending) {
    const auto prepared = resolve_path_internal(item.explicit_path, env, false, item.delay_tag, true);
    if (!prepared.ok) {
      schedule.error = prepared.error;
      return schedule;
    }
    schedule.shots.push_back({prepared.path, item.delay_ns});
  }

  if (cli.overlay_screenshot.enabled) {
    const auto prepared = resolve_path_internal(cli.overlay_screenshot.explicit_path, env, true, {}, true);
    if (!prepared.ok) {
      schedule.error = prepared.error;
      return schedule;
    }
    schedule.overlay_output_path = prepared.path;
  }

  std::stable_sort(schedule.shots.begin(), schedule.shots.end(),
                   [](const ScheduledScreenshotShot& a, const ScheduledScreenshotShot& b) {
                     return a.delay_ns < b.delay_ns;
                   });

  schedule.ok = true;
  return schedule;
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
  std::stable_sort(plan_.shots.begin(), plan_.shots.end(),
                   [](const ScheduledScreenshotShot& a, const ScheduledScreenshotShot& b) {
                     return a.delay_ns < b.delay_ns;
                   });

  main_state_.window = plan_.main_window;
  main_state_.label = QStringLiteral("main");
  main_state_.required = !plan_.shots.empty();

  overlay_state_.window = plan_.overlay_window;
  overlay_state_.label = QStringLiteral("overlay");
  overlay_state_.required = !plan_.shots.empty() || !plan_.overlay_output_path.isEmpty();

  shot_timer_ = new QTimer(this);
  shot_timer_->setSingleShot(true);
  shot_timer_->setTimerType(Qt::PreciseTimer);
  connect(shot_timer_, &QTimer::timeout, this, &ScreenshotCaptureSession::scheduleNextShot);
}

ScreenshotCaptureSession::~ScreenshotCaptureSession() = default;

void ScreenshotCaptureSession::start() {
  if (started_) return;
  started_ = true;

  if (plan_.shots.empty() && plan_.overlay_output_path.isEmpty()) {
    first_error_ = QStringLiteral("No screenshot outputs configured");
    completeSession();
    return;
  }

  if (main_state_.required) armWindow(main_state_);
  if (overlay_state_.required) armWindow(overlay_state_);

  beginScheduleIfReady();
}

void ScreenshotCaptureSession::armWindow(WindowReadyState& state) {
  if (!state.window) {
    state.ready = true;
    if (first_error_.isEmpty()) {
      first_error_ = QStringLiteral("Screenshot target window '%1' is unavailable").arg(state.label);
    }
    return;
  }

  state.settle_timer = new QTimer(this);
  state.settle_timer->setSingleShot(true);
  state.settle_timer->setInterval(settle_ms_);
  connect(state.settle_timer, &QTimer::timeout, this, [this, &state] { markWindowReady(state); });

  state.fallback_timer = new QTimer(this);
  state.fallback_timer->setSingleShot(true);
  state.fallback_timer->setInterval(fallback_timeout_ms_);
  connect(state.fallback_timer, &QTimer::timeout, this, [this, &state] { markWindowReady(state); });

  // QQuickWindow::frameSwapped may be emitted from the render thread, so queue onto the GUI thread.
  connect(state.window, &QQuickWindow::frameSwapped, this,
          [&state] {
            if (state.ready || state.frame_seen) return;
            state.frame_seen = true;
            if (state.fallback_timer) state.fallback_timer->stop();
            if (state.settle_timer) state.settle_timer->start();
          },
          Qt::QueuedConnection);

  state.fallback_timer->start();
  state.window->requestUpdate();
}

void ScreenshotCaptureSession::markWindowReady(WindowReadyState& state) {
  if (finished_ || state.ready) return;
  state.ready = true;

  if (state.settle_timer) state.settle_timer->stop();
  if (state.fallback_timer) state.fallback_timer->stop();

  if (!state.window && first_error_.isEmpty()) {
    first_error_ = QStringLiteral("Screenshot target window '%1' closed before capture").arg(state.label);
  }
  beginScheduleIfReady();
}

void ScreenshotCaptureSession::beginScheduleIfReady() {
  if (finished_ || schedule_started_) return;
  if (main_state_.required && !main_state_.ready) return;
  if (overlay_state_.required && !overlay_state_.ready) return;

  schedule_started_ = true;

  if (!first_error_.isEmpty()) {
    completeSession();
    return;
  }

  // Establish monotonic t = 0 once initial rendering has settled.
  monotonic_clock_.start();

  if (!plan_.overlay_output_path.isEmpty()) {
    if (!overlay_state_.window) {
      first_error_ = QStringLiteral("Screenshot target window 'overlay' closed before capture");
      completeSession();
      return;
    }
    const QImage overlay_img = overlay_state_.window->grabWindow();
    QString save_error;
    if (!save_screenshot_image(overlay_img, plan_.overlay_output_path, &save_error)) {
      first_error_ = save_error;
      completeSession();
      return;
    }
    saved_paths_.append(plan_.overlay_output_path);
    emit shotCaptured(plan_.overlay_output_path);
  }

  scheduleNextShot();
}

void ScreenshotCaptureSession::scheduleNextShot() {
  if (finished_) return;
  if (!first_error_.isEmpty() || next_shot_index_ >= plan_.shots.size()) {
    completeSession();
    return;
  }

  const std::int64_t target_ns = plan_.shots[next_shot_index_].delay_ns;
  const std::int64_t elapsed_ns = static_cast<std::int64_t>(monotonic_clock_.nsecsElapsed());
  const std::int64_t remaining_ns = target_ns - elapsed_ns;

  if (remaining_ns <= 0) {
    captureCurrentShot();
    return;
  }

  const std::int64_t remaining_ms = (remaining_ns + kNsPerMillisecond - 1) / kNsPerMillisecond;
  const int chunk_ms = static_cast<int>(std::clamp<std::int64_t>(remaining_ms, 1, kMaxTimerChunkMs));
  shot_timer_->start(chunk_ms);
}

void ScreenshotCaptureSession::captureCurrentShot() {
  if (finished_ || next_shot_index_ >= plan_.shots.size()) return;

  const auto& shot = plan_.shots[next_shot_index_];
  if (!main_state_.window) {
    first_error_ = QStringLiteral("Screenshot target window 'main' closed before capture");
    completeSession();
    return;
  }
  if (!overlay_state_.window) {
    first_error_ = QStringLiteral("Screenshot target window 'overlay' closed before capture");
    completeSession();
    return;
  }

  const QImage main_img = main_state_.window->grabWindow();
  const QImage overlay_img = overlay_state_.window->grabWindow();
  const QImage composite =
      compose_screenshot_canvas(main_img, overlay_img, plan_.canvas_padding, plan_.canvas_gap);

  QString save_error;
  if (!save_screenshot_image(composite, shot.output_path, &save_error)) {
    first_error_ = save_error;
    completeSession();
    return;
  }

  saved_paths_.append(shot.output_path);
  ++next_shot_index_;
  emit shotCaptured(shot.output_path);
  scheduleNextShot();
}

void ScreenshotCaptureSession::completeSession() {
  if (finished_) return;
  finished_ = true;
  if (shot_timer_) shot_timer_->stop();
  emit finished(first_error_.isEmpty(), saved_paths_, first_error_);
}
} // namespace beatglass::desktop
