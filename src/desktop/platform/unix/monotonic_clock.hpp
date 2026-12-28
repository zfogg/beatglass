#pragma once
#include <cstdint>
#include <ctime>

namespace beatglass::platform::unix_clock {
/** Read POSIX ``CLOCK_MONOTONIC`` in nanoseconds; sets ``valid`` false if the clock query fails. */
inline std::uint64_t monotonic_time_ns(bool& valid) noexcept {
  timespec ts{};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0 && ts.tv_sec >= 0 && ts.tv_nsec >= 0) {
    valid = true;
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ULL +
           static_cast<std::uint64_t>(ts.tv_nsec);
  }
  valid = false;
  return 0;
}
} // namespace beatglass::platform::unix_clock
