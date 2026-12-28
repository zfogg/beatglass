#pragma once

#include <cstdint>
#include <limits>

namespace beatglass::util {

/** Convert a monotonic counter reading ``ticks`` at ``frequency`` ticks/second into nanoseconds
 * without intermediate 64-bit overflow.
 *
 * Returns ``0`` when ``frequency == 0`` and saturates to ``UINT64_MAX`` if the resulting nanosecond
 * value would exceed the 64-bit unsigned range. Real-time safe (``constexpr``, ``noexcept``, zero
 * allocation, zero locks). */
constexpr std::uint64_t ticks_to_ns(std::uint64_t ticks, std::uint64_t frequency) noexcept {
  if (frequency == 0) return 0;
  constexpr std::uint64_t kNsPerSecond = 1'000'000'000ULL;
  constexpr std::uint64_t kMaxSafeMul = std::numeric_limits<std::uint64_t>::max() / kNsPerSecond;

  const std::uint64_t whole = ticks / frequency;
  const std::uint64_t rem = ticks % frequency;

  if (whole > kMaxSafeMul) {
    return std::numeric_limits<std::uint64_t>::max();
  }
  const std::uint64_t whole_ns = whole * kNsPerSecond;

  std::uint64_t frac_ns = 0;
  if (rem <= kMaxSafeMul) {
    frac_ns = (rem * kNsPerSecond) / frequency;
  } else {
    // Exact portable 128-by-64 division of (rem * kNsPerSecond) / frequency for frequencies > 18.4 GHz.
    const std::uint64_t rem_lo = rem & 0xFFFFFFFFULL;
    const std::uint64_t rem_hi = rem >> 32;
    const std::uint64_t p0 = rem_lo * kNsPerSecond;
    const std::uint64_t p1 = rem_hi * kNsPerSecond + (p0 >> 32);
    const std::uint64_t hi = p1 >> 32;
    const std::uint64_t lo = (p1 << 32) | (p0 & 0xFFFFFFFFULL);

    std::uint64_t r = hi;
    std::uint64_t q = 0;
    for (int bit = 63; bit >= 0; --bit) {
      const bool carry = (r >> 63) != 0;
      r = (r << 1) | ((lo >> bit) & 1ULL);
      q <<= 1;
      if (carry || r >= frequency) {
        r -= frequency;
        q |= 1ULL;
      }
    }
    frac_ns = q;
  }

  if (whole_ns > std::numeric_limits<std::uint64_t>::max() - frac_ns) {
    return std::numeric_limits<std::uint64_t>::max();
  }
  return whole_ns + frac_ns;
}

/** Read the host monotonic clock in nanoseconds.
 *
 * Uses ``clock_gettime(CLOCK_MONOTONIC, ...)`` on POSIX platforms and ``QueryPerformanceCounter`` /
 * ``QueryPerformanceFrequency`` on Windows. Sets ``valid`` to ``true`` on success; sets ``valid`` to
 * ``false`` and returns ``0`` if the OS clock query fails or reports negative values.
 *
 * Real-time safe: ``noexcept``, zero heap allocations, zero blocking locks, and safe to call from
 * audio capture callbacks. */
std::uint64_t monotonic_time_ns(bool& valid) noexcept;

} // namespace beatglass::util
