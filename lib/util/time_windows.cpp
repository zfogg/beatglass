#include "beatglass/util/time.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace beatglass::util {

std::uint64_t monotonic_time_ns(bool& valid) noexcept {
  LARGE_INTEGER freq{};
  LARGE_INTEGER counter{};
  if (QueryPerformanceFrequency(&freq) && QueryPerformanceCounter(&counter) &&
      freq.QuadPart > 0 && counter.QuadPart >= 0) {
    valid = true;
    return ticks_to_ns(static_cast<std::uint64_t>(counter.QuadPart),
                       static_cast<std::uint64_t>(freq.QuadPart));
  }
  valid = false;
  return 0;
}

} // namespace beatglass::util
