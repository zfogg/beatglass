#include <catch2/catch_test_macros.hpp>
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include <cstdlib>
#include <cerrno>

TEST_CASE("discovery classifies permission and daemon errors as retryable") {
  beatglass::pipewire::Discovery permission{{}, -EACCES, "permission denied"};
  beatglass::pipewire::Discovery daemon{{}, -ECONNREFUSED, "daemon unavailable"};
  beatglass::pipewire::Discovery malformed{{}, -EINVAL, "invalid request"};
  CHECK(permission.retryable());
  CHECK(daemon.retryable());
  CHECK_FALSE(malformed.retryable());
}

TEST_CASE("registry discovery selects only addressable output sinks") {
  beatglass::pipewire::RegistrySnapshot nodes;
  constexpr auto node = "PipeWire:Interface:Node";
  nodes.add(1, node, "Audio/Sink", "123", "output", "Speakers");
  nodes.add(2, node, "Audio/Source", "124", "microphone", "Mic");
  nodes.add(3, node, "Audio/Sink", "", "bad", nullptr);
  nodes.add(4, "PipeWire:Interface:Device", "Audio/Sink", "125", "device", nullptr);
  nodes.add(6, node, "Audio/Sink", "123", "output-duplicate", "Duplicate");
  auto sinks = nodes.sinks();
  REQUIRE(sinks.size() == 1);
  CHECK(sinks[0].serial == "123");
  CHECK(sinks[0].description == "Duplicate");
}

TEST_CASE("registry discovery de-duplicates a sink serial across registry globals") {
  beatglass::pipewire::RegistrySnapshot nodes;
  nodes.add(1, "PipeWire:Interface:Node", "Audio/Sink", "same", "first", "First");
  nodes.add(2, "PipeWire:Interface:Node", "Audio/Sink", "same", "second", "Second");
  const auto sinks = nodes.sinks();
  REQUIRE(sinks.size() == 1);
  CHECK(sinks.front().serial == "same");
  CHECK(sinks.front().description == "Second");
}
TEST_CASE("registry snapshot handles fallback names and removal") {
  beatglass::pipewire::RegistrySnapshot nodes;
  nodes.add(5, "PipeWire:Interface:Node", "Audio/Sink", "5", "sink", nullptr);
  REQUIRE(nodes.sinks().size() == 1);
  CHECK(nodes.sinks()[0].description == "sink");
  nodes.remove(5);
  CHECK(nodes.sinks().empty());
}
TEST_CASE("unreachable PipeWire daemon is an error, not an empty success") {
  REQUIRE(setenv("PIPEWIRE_REMOTE", "beatglass-test-nonexistent-server", 1) == 0);
  auto result = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(500));
  unsetenv("PIPEWIRE_REMOTE");
  CHECK_FALSE(result.error.empty());
  CHECK(result.error_code != 0);
  CHECK(result.sinks.empty());
}

TEST_CASE("default sink metadata JSON parser extracts node name safely") {
  using beatglass::pipewire::parse_default_sink_metadata;
  const auto parsed = parse_default_sink_metadata(
      R"({"name":"alsa_output.usb-Logitech_G733.analog-stereo"})");
  REQUIRE(parsed.has_value());
  CHECK(*parsed == "alsa_output.usb-Logitech_G733.analog-stereo");

  // Top-level "name" after other keys (including nested objects/arrays) is parsed accurately.
  const auto after_nested = parse_default_sink_metadata(
      R"({"meta":{"name":"nested-ignored"},"flags":[true,false,null,42],"name":"alsa_output.real"})");
  REQUIRE(after_nested.has_value());
  CHECK(*after_nested == "alsa_output.real");

  // Non-string "name" values must fail closed instead of scanning into subsequent keys.
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":null,"other":"x"})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":123,"other":"x"})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":true,"other":"x"})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":["x"],"other":"y"})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"other":{"name":"nested-only"}})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(nullptr).has_value());
  CHECK_FALSE(parse_default_sink_metadata("{}").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":"   "})").has_value());
  CHECK_FALSE(parse_default_sink_metadata(R"({"name":"unterminated)").has_value());
}

TEST_CASE("sink re-identification matches serial first, then unique node name, never wrong sink") {
  using beatglass::pipewire::find_reidentified_sink;
  using beatglass::pipewire::Sink;
  const std::vector<Sink> sinks{
      {"101", "alsa_output.hdmi", "HDMI", 48000, 2, false},
      {"202", "alsa_output.headset", "Headset", 48000, 2, true},
  };
  const auto* exact = find_reidentified_sink(sinks, "202", "alsa_output.headset");
  REQUIRE(exact != nullptr);
  CHECK(exact->serial == "202");

  // Server restart changed serial from 20 -> 202, node.name stayed unique.
  const auto* reid = find_reidentified_sink(sinks, "20", "alsa_output.headset");
  REQUIRE(reid != nullptr);
  CHECK(reid->serial == "202");

  // Removed sink must return nullptr rather than falling back to HDMI.
  CHECK(find_reidentified_sink(sinks, "999", "alsa_output.removed") == nullptr);

  // Ambiguous node name must also refuse silent fallback.
  const std::vector<Sink> ambiguous{
      {"1", "alsa_output.dup", "A", 48000, 2, false},
      {"2", "alsa_output.dup", "B", 48000, 2, false},
  };
  CHECK(find_reidentified_sink(ambiguous, "999", "alsa_output.dup") == nullptr);
}

TEST_CASE("registry snapshot marks default sink and preserves integer and fractional node.rate properties") {
  beatglass::pipewire::RegistrySnapshot nodes;
  nodes.add(1, "PipeWire:Interface:Node", "Audio/Sink", "41", "alsa_output.a", "Speakers", "96000", "2");
  nodes.add(2, "PipeWire:Interface:Node", "Audio/Sink", "42", "alsa_output.b", "Headset", "1/44100", "1");
  nodes.add(3, "PipeWire:Interface:Node", "Audio/Sink", "43", "alsa_output.c", "DAC", "1/96000", "2");
  nodes.add(4, "PipeWire:Interface:Node", "Audio/Sink", "44", "alsa_output.d", "Half", "2/96000", "4");
  nodes.add(5, "PipeWire:Interface:Node", "Audio/Sink", "45", "alsa_output.bad", "BadRate", "0/48000", "-2");
  nodes.set_default_sink_name("alsa_output.b");
  const auto sinks = nodes.sinks();
  REQUIRE(sinks.size() == 5);
  CHECK(sinks[0].sample_rate == 96000);
  CHECK(sinks[0].channels == 2);
  CHECK_FALSE(sinks[0].is_default);
  CHECK(sinks[1].sample_rate == 44100);
  CHECK(sinks[1].channels == 1);
  CHECK(sinks[1].is_default);
  CHECK(sinks[2].sample_rate == 96000);
  CHECK(sinks[3].sample_rate == 48000);
  CHECK(sinks[3].channels == 4);
  // Invalid fraction and negative channels fall back safely to 48000 Hz / 2ch.
  CHECK(sinks[4].sample_rate == 48000);
  CHECK(sinks[4].channels == 2);
}

TEST_CASE("PipeWire runtime guard and RegistryWatcher fail closed against unreachable daemon") {
  beatglass::pipewire::detail::RuntimeGuard outer;
  {
    beatglass::pipewire::detail::RuntimeGuard inner;
    REQUIRE(setenv("PIPEWIRE_REMOTE", "beatglass-test-nonexistent-watcher", 1) == 0);
    beatglass::pipewire::RegistryWatcher watcher;
    CHECK_FALSE(watcher.running());
    int callbacks = 0;
    CHECK_FALSE(watcher.start([&] { ++callbacks; }));
    CHECK_FALSE(watcher.running());
    watcher.stop();
    watcher.stop();
    CHECK(callbacks == 0);
    const auto err = beatglass::pipewire::discover_sinks(std::chrono::milliseconds(200));
    unsetenv("PIPEWIRE_REMOTE");
    CHECK_FALSE(err.error.empty());
    CHECK(err.error_code != 0);
    CHECK(err.retryable());
  }
}
