#include <catch2/catch_test_macros.hpp>
#include "beatglass/util/time.h"
#include <cstdint>
#include <limits>

using beatglass::util::monotonic_time_ns;
using beatglass::util::ticks_to_ns;

TEST_CASE("monotonic_time_ns returns valid non-zero non-decreasing timestamps") {
  static_assert(noexcept(monotonic_time_ns(std::declval<bool&>())));
  bool valid1 = false;
  const std::uint64_t t1 = monotonic_time_ns(valid1);
  REQUIRE(valid1);
  CHECK(t1 > 0);

  bool valid2 = false;
  const std::uint64_t t2 = monotonic_time_ns(valid2);
  REQUIRE(valid2);
  CHECK(t2 >= t1);
}

TEST_CASE("ticks_to_ns converts standard QPC frequencies and huge tick counts without overflow") {
  static_assert(noexcept(ticks_to_ns(0, 0)));
  static_assert(ticks_to_ns(10'000'000ULL, 10'000'000ULL) == 1'000'000'000ULL);

  // Zero frequency fails closed to 0.
  CHECK(ticks_to_ns(0, 0) == 0);
  CHECK(ticks_to_ns(123456789ULL, 0) == 0);

  // Zero ticks yields 0 ns.
  CHECK(ticks_to_ns(0, 10'000'000ULL) == 0);

  // Standard Windows 10 MHz QPC frequency (100 ns per tick).
  CHECK(ticks_to_ns(1ULL, 10'000'000ULL) == 100ULL);
  CHECK(ticks_to_ns(12'345'678ULL, 10'000'000ULL) == 1'234'567'800ULL);

  // Legacy ACPI PM timer / QPC frequency (3,579,545 Hz).
  CHECK(ticks_to_ns(3'579'545ULL, 3'579'545ULL) == 1'000'000'000ULL);
  CHECK(ticks_to_ns(7'159'090ULL, 3'579'545ULL) == 2'000'000'000ULL);
  CHECK(ticks_to_ns(1'000'000ULL, 3'579'545ULL) == 279'365'114ULL);

  // Multi-year uptime (~10 years at 10 MHz) where naive ticks * 1e9 overflows uint64_t.
  constexpr std::uint64_t ten_years_sec = 10ULL * 365ULL * 24ULL * 3600ULL;
  constexpr std::uint64_t qpc_10mhz = 10'000'000ULL;
  constexpr std::uint64_t ten_years_ticks = ten_years_sec * qpc_10mhz + 5'000'000ULL;
  CHECK(ticks_to_ns(ten_years_ticks, qpc_10mhz) == ten_years_sec * 1'000'000'000ULL + 500'000'000ULL);

  // Huge frequency (> 18.4 GHz) exercising the 128-bit fallback branch without overflow.
  constexpr std::uint64_t huge_freq = 100'000'000'000ULL; // 100 GHz
  constexpr std::uint64_t half_sec_ticks = huge_freq / 2ULL;
  CHECK(ticks_to_ns(half_sec_ticks, huge_freq) == 500'000'000ULL);
  CHECK(ticks_to_ns(3ULL * huge_freq + half_sec_ticks, huge_freq) == 3'500'000'000ULL);

  // Extreme frequency near UINT64_MAX (exact half-second).
  constexpr std::uint64_t max_even_freq = std::numeric_limits<std::uint64_t>::max() - 1ULL;
  CHECK(ticks_to_ns(max_even_freq / 2ULL, max_even_freq) == 500'000'000ULL);
  CHECK(ticks_to_ns(max_even_freq, max_even_freq) == 1'000'000'000ULL);

  // Saturation when resulting nanoseconds exceed UINT64_MAX.
  CHECK(ticks_to_ns(std::numeric_limits<std::uint64_t>::max(), 1ULL) ==
        std::numeric_limits<std::uint64_t>::max());
}
