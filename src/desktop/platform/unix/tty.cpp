#include "platform/tty.hpp"
#include <unistd.h>

namespace beatglass::platform {
bool is_standard_io_tty() noexcept {
  return ::isatty(STDIN_FILENO) != 0 || ::isatty(STDOUT_FILENO) != 0 || ::isatty(STDERR_FILENO) != 0;
}
} // namespace beatglass::platform
