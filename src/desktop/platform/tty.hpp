#pragma once

namespace beatglass::platform {
/** Return true when standard input, output, or error is attached to an interactive terminal.
 * Safe to call from any thread; implemented per-OS under ``src/desktop/platform/{unix,windows}/``. */
bool is_standard_io_tty() noexcept;
} // namespace beatglass::platform
