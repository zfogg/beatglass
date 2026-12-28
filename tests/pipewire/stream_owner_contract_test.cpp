#include <catch2/catch_test_macros.hpp>
#include "beatglass/capture/detail/pipewire_stream_owner.hpp"
#include <array>

namespace {
class FakeOwner final : public beatglass::pipewire::detail::StreamOwner {
public:
  bool connect(const Config& config, beatglass::pipewire::MonitorStream&) override {
    if (active) return false;
    last = config; active = !config.serial.empty() && config.sample_rate != 0 && config.channels != 0;
    return active;
  }
  bool connected() const noexcept override { return active; }
  bool process(std::span<const float> samples, std::uint64_t host_time, bool host_time_valid,
               double source_sample_time, bool sample_time_valid,
               bool discontinuity,
               beatglass::pipewire::MonitorStream& handoff) noexcept override {
    return active && handoff.push(samples, host_time, host_time_valid, discontinuity,
                                  source_sample_time, sample_time_valid);
  }
  void report_error(int error_code, beatglass::pipewire::MonitorStream& handoff) noexcept override {
    active = false;
    handoff.on_error(error_code);
  }
  void stop() noexcept override { active = false; }
  Config last;
  bool active = false;
};
}

TEST_CASE("stream owner contract preserves target and negotiated format lifecycle") {
  FakeOwner owner;
  beatglass::pipewire::MonitorStream handoff(7, 48000, 2);
  REQUIRE(owner.connect({"sink-7", 48000, 2}, handoff));
  CHECK(owner.connected());
  CHECK(owner.process(std::array<float, 2>{0.25F, -0.25F}, 42, true, 12.5, true, false, handoff));
  CHECK(owner.last.serial == "sink-7");
  CHECK(owner.last.sample_rate == 48000);
  CHECK(owner.last.channels == 2);
  owner.stop();
  CHECK_FALSE(owner.connected());
  CHECK_FALSE(owner.process(std::array<float, 2>{0.1F, 0.2F}, 43, true, 13.5, true, false, handoff));
  owner.report_error(-32, handoff);
  CHECK_FALSE(owner.connected());
  CHECK(handoff.needs_restart());
  REQUIRE(owner.connect({"sink-8", 44100, 2}, handoff));
  CHECK(owner.connected());
}

TEST_CASE("stream owner rejects incomplete native stream configuration") {
  FakeOwner owner;
  beatglass::pipewire::MonitorStream handoff(8, 48000, 2);
  CHECK_FALSE(owner.connect({"", 48000, 2}, handoff));
  CHECK_FALSE(owner.connected());
  CHECK_FALSE(owner.connect({"sink-8", 0, 2}, handoff));
  CHECK_FALSE(owner.connected());
  owner.stop();
  CHECK_FALSE(owner.connected());
}

TEST_CASE("stream owner treats zero error as a teardown boundary") {
  FakeOwner owner;
  beatglass::pipewire::MonitorStream handoff(9, 48000, 2);
  REQUIRE(owner.connect({"sink-9", 48000, 2}, handoff));
  owner.report_error(0, handoff);
  CHECK_FALSE(owner.connected());
  CHECK(handoff.needs_restart());
  REQUIRE(owner.connect({"sink-9-reacquired", 44100, 2}, handoff));
  CHECK(owner.connected());
}

TEST_CASE("interleaved F32 chunk validator accepts multi-channel frame stride and rejects bad bounds") {
  using beatglass::pipewire::detail::valid_interleaved_f32_chunk;
  // Stereo (2ch): frame stride is 8 bytes, 512 frames = 4096 bytes.
  CHECK(valid_interleaved_f32_chunk(4096, 0, 8192, 8, 2));
  // Mono (1ch): frame stride is 4 bytes.
  CHECK(valid_interleaved_f32_chunk(2048, 0, 4096, 4, 1));
  // Stereo buffer claiming 4-byte stride is rejected.
  CHECK_FALSE(valid_interleaved_f32_chunk(4096, 0, 8192, 4, 2));
  // Partial stereo frame (not divisible by 8 bytes) is rejected.
  CHECK_FALSE(valid_interleaved_f32_chunk(4092, 0, 8192, 8, 2));
  // Out-of-bounds offset + size is rejected.
  CHECK_FALSE(valid_interleaved_f32_chunk(4096, 4096, 6000, 8, 2));
  // Unaligned offset is rejected.
  CHECK_FALSE(valid_interleaved_f32_chunk(4096, 2, 8192, 8, 2));
}

TEST_CASE("PipeWire graph clock ticks scale accurately to stream sample rate") {
  using beatglass::pipewire::detail::pw_ticks_to_stream_samples;
  double samples = 0.0;
  // 1 second of 48 kHz graph ticks mapped onto a 48 kHz stream -> 48000 samples.
  REQUIRE(pw_ticks_to_stream_samples(48000, 1, 48000, 48000, samples));
  CHECK(samples == 48000.0);
  // 1 second of 48 kHz graph ticks mapped onto a 44.1 kHz stream -> 44100 samples (no 8.8% drift).
  REQUIRE(pw_ticks_to_stream_samples(48000, 1, 48000, 44100, samples));
  CHECK(samples == 44100.0);
  // Fractional rate (num > 1): 24000 ticks at 2/48000 s/tick = 1.0 s -> 44100 samples.
  REQUIRE(pw_ticks_to_stream_samples(24000, 2, 48000, 44100, samples));
  CHECK(samples == 44100.0);
  // Invalid or zero inputs fail closed.
  CHECK_FALSE(pw_ticks_to_stream_samples(0, 1, 48000, 48000, samples));
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 0, 48000, 48000, samples));
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 1, 0, 48000, samples));
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 1, 48000, 0, samples));
}
