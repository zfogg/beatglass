#include "platform/tty.hpp"
#include <cstdio>
#include <io.h>

namespace beatglass::platform {
bool is_standard_io_tty() noexcept {
  return ::_isatty(::_fileno(stdin)) != 0 || ::_isatty(::_fileno(stdout)) != 0 ||
         ::_isatty(::_fileno(stderr)) != 0;
}
} // namespace beatglass::platform
