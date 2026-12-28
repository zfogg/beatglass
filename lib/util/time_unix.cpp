#include "beatglass/util/time.h"

#include <ctime>

namespace beatglass::util {

std::uint64_t monotonic_time_ns(bool& valid) noexcept {
  timespec ts{};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0 && ts.tv_sec >= 0 && ts.tv_nsec >= 0) {
    valid = true;
    return static_cast<std::uint64_t>(ts.tv_sec) * 1'000'000'000ULL +
           static_cast<std::uint64_t>(ts.tv_nsec);
  }
  valid = false;
  return 0;
}

} // namespace beatglass::util
