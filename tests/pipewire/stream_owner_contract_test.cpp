#include <catch2/catch_test_macros.hpp>
#include "beatglass/capture/detail/pipewire_stream_owner.hpp"
#include <array>
#include <cstdlib>
#include <vector>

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
  // 0 ticks is valid at stream startup and maps to 0.0 samples.
  REQUIRE(pw_ticks_to_stream_samples(0, 1, 48000, 48000, samples));
  CHECK(samples == 0.0);
  // 1 second of 48 kHz graph ticks mapped onto a 48 kHz stream -> 48000 samples.
  REQUIRE(pw_ticks_to_stream_samples(48000, 1, 48000, 48000, samples));
  CHECK(samples == 48000.0);
  // 1 second of 48 kHz graph ticks mapped onto a 44.1 kHz stream -> 44100 samples (no 8.8% drift).
  REQUIRE(pw_ticks_to_stream_samples(48000, 1, 48000, 44100, samples));
  CHECK(samples == 44100.0);
  // Fractional rate (num > 1): 24000 ticks at 2/48000 s/tick = 1.0 s -> 44100 samples.
  REQUIRE(pw_ticks_to_stream_samples(24000, 2, 48000, 44100, samples));
  CHECK(samples == 44100.0);
  // Large unsigned 64-bit tick values stay positive and accurate.
  REQUIRE(pw_ticks_to_stream_samples(4800000000ULL, 1, 48000, 48000, samples));
  CHECK(samples == 4800000000.0);
  // Zero rate components fail closed.
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 0, 48000, 48000, samples));
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 1, 0, 48000, samples));
  CHECK_FALSE(pw_ticks_to_stream_samples(48000, 1, 48000, 0, samples));
}

TEST_CASE("oversized PipeWire buffers are chunked into frame-aligned CaptureBlock slices") {
  using beatglass::pipewire::detail::push_frame_aligned_chunks;
  constexpr std::uint32_t kRate = 48000;
  constexpr std::uint32_t kChannels = 8;
  constexpr std::size_t kFrames = 2048; // 8ch x 2048 frames = 16384 floats > max_samples (8192)
  std::vector<float> pcm(kFrames * kChannels);
  for (std::size_t i = 0; i < pcm.size(); ++i) {
    pcm[i] = static_cast<float>(i % 97) * 0.01f;
  }

  beatglass::pipewire::MonitorStream handoff(11, kRate, kChannels);
  REQUIRE(push_frame_aligned_chunks(pcm, kRate, kChannels, 1000000000ULL, true,
                                    5000.0, true, false, handoff));

  std::size_t popped_samples = 0;
  std::size_t block_count = 0;
  std::uint64_t prev_host_time = 0;
  double prev_sample_time = -1.0;
  beatglass::coreaudio::CaptureBlock block{};
  while (handoff.pop(block)) {
    REQUIRE(block.sample_count > 0);
    REQUIRE(block.sample_count <= beatglass::coreaudio::CaptureBlock::max_samples);
    REQUIRE(block.sample_count % kChannels == 0);
    CHECK(block.host_time_valid);
    CHECK(block.source_sample_time_valid);
    if (block_count == 0) {
      CHECK(block.host_time == 1000000000ULL);
      CHECK(block.source_sample_time == 5000.0);
    } else {
      CHECK(block.host_time > prev_host_time);
      CHECK(block.source_sample_time > prev_sample_time);
      CHECK_FALSE(block.discontinuity);
    }
    prev_host_time = block.host_time;
    prev_sample_time = block.source_sample_time;
    popped_samples += block.sample_count;
    ++block_count;
  }
  CHECK(block_count == 2);
  CHECK(popped_samples == pcm.size());

  // Malformed partial-frame spans fail closed.
  CHECK_FALSE(push_frame_aligned_chunks(std::span<const float>(pcm).subspan(0, 7),
                                        kRate, kChannels, 0, false, 0.0, false, false, handoff));
}

TEST_CASE("PipeWire clock continuity tracker detects backward jumps, gaps, and lost timing") {
  beatglass::pipewire::detail::PwClockContinuity clock;
  // Normal 512-frame progression has no discontinuity.
  CHECK_FALSE(clock.observe(1000, 1000.0, true, 512));
  CHECK_FALSE(clock.observe(1512, 1512.0, true, 512));
  // Missed quantum (gap of 1024 frames) triggers discontinuity.
  CHECK(clock.observe(3048, 3048.0, true, 512));
  // Steady continuation afterwards clears discontinuity.
  CHECK_FALSE(clock.observe(3560, 3560.0, true, 512));
  // Backward tick jump triggers discontinuity.
  CHECK(clock.observe(100, 100.0, true, 512));
  // Loss of previously valid timing triggers discontinuity.
  CHECK(clock.observe(0, 0.0, false, 512));
  // Subsequent invalid timing does not repeatedly fire.
  CHECK_FALSE(clock.observe(0, 0.0, false, 512));
  clock.reset();
  CHECK_FALSE(clock.observe(0, 0.0, true, 512));
}

#if defined(BEATGLASS_HAS_PIPEWIRE)
TEST_CASE("native LinuxStreamOwner validates config and cleans up across failed reconnects") {
  auto owner = beatglass::pipewire::detail::make_linux_stream_owner();
  REQUIRE(owner);
  beatglass::pipewire::MonitorStream handoff(21, 48000, 2);

  CHECK_FALSE(owner->connect({"", 48000, 2}, handoff));
  CHECK_FALSE(owner->connect({"sink-1", 0, 2}, handoff));
  CHECK_FALSE(owner->connect({"sink-1", 48000, 0}, handoff));
  CHECK_FALSE(owner->connected());

  // Connect against unreachable remote fails closed and records native error on handoff.
  REQUIRE(setenv("PIPEWIRE_REMOTE", "beatglass-test-no-such-stream-remote", 1) == 0);
  CHECK_FALSE(owner->connect({"999999", 48000, 2}, handoff));
  CHECK_FALSE(owner->connected());
  CHECK(handoff.needs_restart());
  CHECK(handoff.error_code() != 0);

  // Reconnecting after failure without an intervening stop() cleans up cleanly.
  REQUIRE(handoff.restart(22, 48000, 2));
  CHECK_FALSE(owner->connect({"999999", 48000, 2}, handoff));
  unsetenv("PIPEWIRE_REMOTE");
  CHECK_FALSE(owner->connected());
  owner->stop();
  owner->stop();
}
#endif
