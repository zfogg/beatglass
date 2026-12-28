#include <catch2/catch_test_macros.hpp>
#include "beatglass/capture/pipewire_source.hpp"
#include "beatglass/core/telemetry.hpp"
#include <arpa/inet.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <netinet/in.h>
#include <optional>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beatglass::coreaudio {
struct CaptureFifoTestAccess {
  static void set_next_frame(CaptureFifo& fifo, std::uint64_t next_frame) noexcept {
    fifo.next_frame_ = next_frame;
  }
};
}  // namespace beatglass::coreaudio

namespace beatglass::pipewire {
struct MonitorStreamTestAccess {
  static void set_next_frame(MonitorStream& stream, std::uint64_t next_frame) noexcept {
    if (stream.fifo_) {
      coreaudio::CaptureFifoTestAccess::set_next_frame(*stream.fifo_, next_frame);
    }
  }
};
}  // namespace beatglass::pipewire

namespace {

struct DecodedSpan {
  std::string name;
  std::unordered_map<std::string, std::int64_t> int_attrs;
  std::unordered_map<std::string, bool> bool_attrs;
  std::unordered_map<std::string, std::string> string_attrs;
};

struct PbField {
  std::uint32_t field_number{0};
  std::uint8_t wire_type{0};
  std::uint64_t varint{0};
  std::uint64_t fixed64{0};
  std::size_t data_offset{0};
  std::size_t data_len{0};
};

bool read_varint(const std::uint8_t* data, std::size_t end, std::size_t& pos, std::uint64_t& out) {
  out = 0;
  unsigned shift = 0;
  while (pos < end && shift < 64) {
    const std::uint8_t byte = data[pos++];
    out |= static_cast<std::uint64_t>(byte & 0x7FU) << shift;
    if ((byte & 0x80U) == 0) return true;
    shift += 7;
  }
  return false;
}

bool read_field(const std::uint8_t* data, std::size_t end, std::size_t& pos, PbField& out) {
  std::uint64_t tag = 0;
  if (!read_varint(data, end, pos, tag)) return false;
  out.field_number = static_cast<std::uint32_t>(tag >> 3);
  out.wire_type = static_cast<std::uint8_t>(tag & 0x7U);
  out.varint = 0;
  out.fixed64 = 0;
  out.data_offset = 0;
  out.data_len = 0;
  switch (out.wire_type) {
    case 0:
      return read_varint(data, end, pos, out.varint);
    case 1:
      if (end - pos < 8) return false;
      std::memcpy(&out.fixed64, data + pos, 8);
      pos += 8;
      return true;
    case 2: {
      std::uint64_t len = 0;
      if (!read_varint(data, end, pos, len) || len > end - pos) return false;
      out.data_offset = pos;
      out.data_len = static_cast<std::size_t>(len);
      pos += out.data_len;
      return true;
    }
    case 5:
      if (end - pos < 4) return false;
      pos += 4;
      return true;
    default:
      return false;
  }
}

void decode_otlp_traces(const std::vector<std::uint8_t>& body, std::vector<DecodedSpan>& out) {
  const auto* data = body.data();
  std::size_t pos = 0;
  PbField rm{};
  while (pos < body.size() && read_field(data, body.size(), pos, rm)) {
    if (rm.field_number != 1 || rm.wire_type != 2) continue;  // ResourceSpans
    std::size_t rpos = rm.data_offset;
    const std::size_t rend = rm.data_offset + rm.data_len;
    PbField sm{};
    while (rpos < rend && read_field(data, rend, rpos, sm)) {
      if (sm.field_number != 2 || sm.wire_type != 2) continue;  // ScopeSpans
      std::size_t spos = sm.data_offset;
      const std::size_t send = sm.data_offset + sm.data_len;
      PbField sp{};
      while (spos < send && read_field(data, send, spos, sp)) {
        if (sp.field_number != 2 || sp.wire_type != 2) continue;  // Span
        DecodedSpan span;
        std::size_t fpos = sp.data_offset;
        const std::size_t fend = sp.data_offset + sp.data_len;
        PbField f{};
        while (fpos < fend && read_field(data, fend, fpos, f)) {
          if (f.field_number == 5 && f.wire_type == 2) {  // name
            span.name.assign(reinterpret_cast<const char*>(data + f.data_offset), f.data_len);
          } else if (f.field_number == 9 && f.wire_type == 2) {  // attributes (KeyValue)
            std::string key;
            std::size_t kvpos = f.data_offset;
            const std::size_t kvend = f.data_offset + f.data_len;
            PbField kv{};
            while (kvpos < kvend && read_field(data, kvend, kvpos, kv)) {
              if (kv.field_number == 1 && kv.wire_type == 2) {
                key.assign(reinterpret_cast<const char*>(data + kv.data_offset), kv.data_len);
              } else if (kv.field_number == 2 && kv.wire_type == 2 && !key.empty()) {  // AnyValue
                std::size_t avpos = kv.data_offset;
                const std::size_t avend = kv.data_offset + kv.data_len;
                PbField av{};
                while (avpos < avend && read_field(data, avend, avpos, av)) {
                  if (av.field_number == 1 && av.wire_type == 2) {
                    span.string_attrs[key].assign(
                        reinterpret_cast<const char*>(data + av.data_offset), av.data_len);
                  } else if (av.field_number == 2 && av.wire_type == 0) {
                    span.bool_attrs[key] = av.varint != 0;
                  } else if (av.field_number == 3 && av.wire_type == 0) {
                    span.int_attrs[key] = static_cast<std::int64_t>(av.varint);
                  }
                }
              }
            }
          }
        }
        out.push_back(std::move(span));
      }
    }
  }
}

void decode_otlp_metrics(const std::vector<std::uint8_t>& body,
                         std::unordered_map<std::string, double>& latest_counters) {
  const auto* data = body.data();
  std::size_t pos = 0;
  PbField rm{};
  while (pos < body.size() && read_field(data, body.size(), pos, rm)) {
    if (rm.field_number != 1 || rm.wire_type != 2) continue;  // ResourceMetrics
    std::size_t rpos = rm.data_offset;
    const std::size_t rend = rm.data_offset + rm.data_len;
    PbField sm{};
    while (rpos < rend && read_field(data, rend, rpos, sm)) {
      if (sm.field_number != 2 || sm.wire_type != 2) continue;  // ScopeMetrics
      std::size_t spos = sm.data_offset;
      const std::size_t send = sm.data_offset + sm.data_len;
      PbField mf{};
      while (spos < send && read_field(data, send, spos, mf)) {
        if (mf.field_number != 2 || mf.wire_type != 2) continue;  // Metric
        std::string name;
        std::optional<double> sum_value;
        std::size_t mpos = mf.data_offset;
        const std::size_t mend = mf.data_offset + mf.data_len;
        PbField f{};
        while (mpos < mend && read_field(data, mend, mpos, f)) {
          if (f.field_number == 1 && f.wire_type == 2) {
            name.assign(reinterpret_cast<const char*>(data + f.data_offset), f.data_len);
          } else if (f.field_number == 7 && f.wire_type == 2) {  // Sum
            std::size_t sumpos = f.data_offset;
            const std::size_t sumend = f.data_offset + f.data_len;
            PbField dp{};
            while (sumpos < sumend && read_field(data, sumend, sumpos, dp)) {
              if (dp.field_number != 1 || dp.wire_type != 2) continue;  // DataPoint
              std::size_t dpos = dp.data_offset;
              const std::size_t dend = dp.data_offset + dp.data_len;
              PbField df{};
              while (dpos < dend && read_field(data, dend, dpos, df)) {
                if (df.field_number == 4 && df.wire_type == 1) {  // as_double
                  double val = 0.0;
                  std::memcpy(&val, &df.fixed64, sizeof(val));
                  sum_value = val;
                } else if (df.field_number == 6 && df.wire_type == 1) {  // as_int
                  std::int64_t ival = 0;
                  std::memcpy(&ival, &df.fixed64, sizeof(ival));
                  sum_value = static_cast<double>(ival);
                }
              }
            }
          }
        }
        if (!name.empty() && sum_value.has_value()) {
          latest_counters[name] = *sum_value;
        }
      }
    }
  }
}

class LocalOtlpCollector {
public:
  LocalOtlpCollector() {
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) return;
    int yes = 1;
    ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
        ::listen(listen_fd_, 16) != 0) {
      ::close(listen_fd_);
      listen_fd_ = -1;
      return;
    }
    socklen_t len = sizeof(addr);
    if (::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&addr), &len) != 0) {
      ::close(listen_fd_);
      listen_fd_ = -1;
      return;
    }
    port_ = ntohs(addr.sin_port);
    server_ = std::thread([this] { serve(); });
  }

  ~LocalOtlpCollector() { stop(); }

  bool ok() const noexcept { return listen_fd_ >= 0 && port_ != 0; }
  std::string endpoint() const { return "http://127.0.0.1:" + std::to_string(port_); }

  void stop() {
    if (stopped_.exchange(true)) return;
    if (listen_fd_ >= 0) {
      ::shutdown(listen_fd_, SHUT_RDWR);
      ::close(listen_fd_);
      listen_fd_ = -1;
    }
    if (server_.joinable()) server_.join();
  }

  std::vector<DecodedSpan> spans_named(std::string_view name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<DecodedSpan> matching;
    for (const auto& s : spans_) {
      if (s.name == name) matching.push_back(s);
    }
    return matching;
  }

  std::optional<double> counter_value(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = latest_counters_.find(name);
    if (it == latest_counters_.end()) return std::nullopt;
    return it->second;
  }

private:
  void serve() {
    while (!stopped_.load()) {
      const int fd = ::accept(listen_fd_, nullptr, nullptr);
      if (fd < 0) break;
      handle_client(fd);
      ::close(fd);
    }
  }

  void handle_client(int fd) {
    std::string raw;
    char buf[4096];
    std::size_t header_end = std::string::npos;
    std::size_t content_length = 0;
    while (true) {
      const ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
      if (n <= 0) break;
      raw.append(buf, static_cast<std::size_t>(n));
      if (header_end == std::string::npos) {
        header_end = raw.find("\r\n\r\n");
        if (header_end != std::string::npos) {
          const std::string_view headers(raw.data(), header_end);
          std::size_t pos = 0;
          while (pos < headers.size()) {
            const std::size_t eol = headers.find("\r\n", pos);
            const std::string_view line = headers.substr(pos, eol - pos);
            constexpr std::string_view kCl = "content-length:";
            if (line.size() >= kCl.size()) {
              bool match = true;
              for (std::size_t i = 0; i < kCl.size(); ++i) {
                const char c = line[i];
                const char lc = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
                if (lc != kCl[i]) {
                  match = false;
                  break;
                }
              }
              if (match) {
                content_length = static_cast<std::size_t>(std::strtoull(
                    std::string(line.substr(kCl.size())).c_str(), nullptr, 10));
              }
            }
            if (eol == std::string_view::npos) break;
            pos = eol + 2;
          }
        }
      }
      if (header_end != std::string::npos && raw.size() >= header_end + 4 + content_length) {
        break;
      }
    }
    if (header_end != std::string::npos) {
      const std::size_t first_sp = raw.find(' ');
      const std::size_t second_sp = first_sp == std::string::npos ? std::string::npos : raw.find(' ', first_sp + 1);
      const std::string path = (first_sp != std::string::npos && second_sp != std::string::npos)
                                   ? raw.substr(first_sp + 1, second_sp - first_sp - 1)
                                   : std::string{};
      const std::size_t body_start = header_end + 4;
      const std::size_t body_len = std::min(content_length, raw.size() - body_start);
      std::vector<std::uint8_t> body(body_len);
      if (body_len > 0) std::memcpy(body.data(), raw.data() + body_start, body_len);

      std::lock_guard<std::mutex> lock(mutex_);
      if (path == "/v1/traces") {
        decode_otlp_traces(body, spans_);
      } else if (path == "/v1/metrics") {
        decode_otlp_metrics(body, latest_counters_);
      }
    }
    constexpr char kResp[] =
        "HTTP/1.1 200 OK\r\nContent-Type: application/x-protobuf\r\n"
        "Content-Length: 0\r\nConnection: close\r\n\r\n";
    (void)::send(fd, kResp, sizeof(kResp) - 1, MSG_NOSIGNAL);
  }

  int listen_fd_{-1};
  std::uint16_t port_{0};
  std::atomic<bool> stopped_{false};
  std::thread server_;
  mutable std::mutex mutex_;
  std::vector<DecodedSpan> spans_;
  std::unordered_map<std::string, double> latest_counters_;
};

class ScopedOtlpEnv {
public:
  explicit ScopedOtlpEnv(const std::string& endpoint) {
    save("OTEL_EXPORTER_OTLP_ENDPOINT");
    save("OTEL_SDK_DISABLED");
    save("OTEL_TRACES_EXPORTER");
    save("OTEL_METRICS_EXPORTER");
    ::setenv("OTEL_EXPORTER_OTLP_ENDPOINT", endpoint.c_str(), 1);
    ::unsetenv("OTEL_SDK_DISABLED");
    ::unsetenv("OTEL_TRACES_EXPORTER");
    ::unsetenv("OTEL_METRICS_EXPORTER");
  }

  ~ScopedOtlpEnv() {
    for (const auto& [k, v] : saved_) {
      if (v.has_value()) {
        ::setenv(k.c_str(), v->c_str(), 1);
      } else {
        ::unsetenv(k.c_str());
      }
    }
  }

private:
  void save(const char* name) {
    const char* val = std::getenv(name);
    saved_.emplace_back(name, val ? std::optional<std::string>(val) : std::nullopt);
  }
  std::vector<std::pair<std::string, std::optional<std::string>>> saved_;
};

beatglass::telemetry::TelemetryConfig make_test_telemetry_config(const std::string& endpoint) {
  beatglass::telemetry::TelemetryConfig cfg;
  cfg.service_name = "beatglass-pipewire-telemetry-test";
  cfg.command_name = "pipewire_tests";
  cfg.default_endpoint = endpoint;
  cfg.enable_default_endpoint = true;
  cfg.realtime_sample_rate = 1.0;
  cfg.realtime_max_per_second = 1000;
  cfg.metrics_interval_ms = 60000;
  cfg.tick_interval_ms = 20;
  return cfg;
}

}  // namespace

TEST_CASE("PipeWire source adapter rejects invalid start without active context") {
  auto backend = beatglass::pipewire::make_monitor_backend();
  REQUIRE(backend);
  CHECK_FALSE(backend->start_stream("", 1, 48000, 2));
  const auto status = backend->poll_status();
  CHECK_FALSE(status.active);
  CHECK(status.requires_reacquisition());
  CHECK_FALSE(status.has_context());
}

TEST_CASE("PipeWire source adapter fails closed for an unknown target") {
  auto backend = beatglass::pipewire::make_monitor_backend();
  REQUIRE(backend);
  REQUIRE(setenv("PIPEWIRE_REMOTE", "beatglass-test-no-such-remote", 1) == 0);
  CHECK_FALSE(backend->start_stream("__beatglass_unknown_target__", 42, 48000, 2));
  unsetenv("PIPEWIRE_REMOTE");
  CHECK_FALSE(backend->selected_active());
  CHECK(backend->poll_status().requires_reacquisition());
  CHECK_FALSE(backend->reacquire("__beatglass_unknown_target__", 43, 48000, 2));
  CHECK_FALSE(backend->selected_active());
}

TEST_CASE("PipeWire monitor session requires a fresh epoch after callback failure") {
  beatglass::pipewire::MonitorSession session;
  REQUIRE(session.start("sink-a", 10, 48000, 2));
  const float samples[] = {0.1F, -0.1F};
  CHECK(session.on_process(samples, 100, true, 0.0, false));
  session.native_handoff()->on_error(-32);
  auto failed = session.poll_status();
  CHECK_FALSE(failed.active);
  CHECK(failed.needs_restart);
  CHECK(failed.has_error());
  CHECK(failed.discontinuity);
  CHECK_FALSE(session.restart(10, 48000, 2));
  REQUIRE(session.restart(11, 44100, 1));
  CHECK(session.epoch() == 11);
  REQUIRE(session.format());
  CHECK(session.format()->sample_rate == 44100);
  CHECK(session.format()->channels == 1);
  CHECK_FALSE(session.accepts_epoch(10));
  CHECK(session.accepts_epoch(11));
}

TEST_CASE("PipeWire poll_status before first push emits no spurious startup discontinuity") {
  LocalOtlpCollector collector;
  REQUIRE(collector.ok());
  ScopedOtlpEnv env(collector.endpoint());
  beatglass::telemetry::TelemetrySession otel(make_test_telemetry_config(collector.endpoint()));

  beatglass::pipewire::MonitorSession session;
  REQUIRE(session.start("sink-startup", 100, 48000, 2));

  // Polling before the first callback push must not report or emit a startup discontinuity.
  const auto pre_push = session.poll_status();
  CHECK(pre_push.active);
  CHECK_FALSE(pre_push.needs_restart);
  CHECK_FALSE(pre_push.discontinuity);
  CHECK_FALSE(pre_push.overflowed);
  CHECK(pre_push.error_code == 0);
  CHECK(pre_push.usable());
  REQUIRE(session.native_handoff() != nullptr);
  CHECK(session.native_handoff()->dropped_frames() == 0);

  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.is_active());
    REQUIRE(otel.flush());
    CHECK(collector.spans_named("beatglass.capture.discontinuity").empty());
    CHECK_FALSE(collector.counter_value("beatglass.capture.discontinuities").has_value());
    CHECK_FALSE(collector.counter_value("beatglass.capture.dropped_frames").has_value());
  }

  // First pushed block still carries the initial epoch discontinuity marker for downstream DSP.
  const std::array<float, 4> block_samples{0.1F, -0.1F, 0.2F, -0.2F};
  REQUIRE(session.on_process(block_samples, 1000, true, 0.0, true));
  beatglass::coreaudio::CaptureBlock popped{};
  REQUIRE(session.pop_current(popped));
  CHECK(popped.discontinuity);

  // Subsequent normal block clears the per-block discontinuity and keeps telemetry silent.
  REQUIRE(session.on_process(block_samples, 2000, true, 2.0, true));
  REQUIRE(session.pop_current(popped));
  CHECK_FALSE(popped.discontinuity);

  const auto steady = session.poll_status();
  CHECK(steady.usable());
  CHECK_FALSE(steady.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.spans_named("beatglass.capture.discontinuity").empty());
    CHECK_FALSE(collector.counter_value("beatglass.capture.discontinuities").has_value());
    CHECK_FALSE(collector.counter_value("beatglass.capture.dropped_frames").has_value());
  }
}

TEST_CASE("PipeWire real FIFO drops emit exact dropped_frames deltas and reset on restart") {
  LocalOtlpCollector collector;
  REQUIRE(collector.ok());
  ScopedOtlpEnv env(collector.endpoint());
  beatglass::telemetry::TelemetrySession otel(make_test_telemetry_config(collector.endpoint()));

  beatglass::pipewire::MonitorSession session;
  REQUIRE(session.start("sink-drops", 200, 48000, 2));
  REQUIRE(session.native_handoff() != nullptr);

  // Fill all 15 usable slots of the 16-slot CaptureFifo without dropping.
  const std::array<float, 8> four_frames{0.1F, -0.1F, 0.2F, -0.2F, 0.3F, -0.3F, 0.4F, -0.4F};
  for (int i = 0; i < 15; ++i) {
    REQUIRE(session.on_process(four_frames, static_cast<std::uint64_t>(i + 1) * 1000, true,
                               static_cast<double>(i * 4), true));
  }
  CHECK(session.native_handoff()->dropped_frames() == 0);
  CHECK_FALSE(session.native_handoff()->overflowed());

  // Overflow the FIFO by 2 bursts of 4 stereo frames = 8 dropped frames.
  CHECK_FALSE(session.on_process(four_frames, 16000, true, 60.0, true));
  CHECK_FALSE(session.on_process(four_frames, 17000, true, 64.0, true));
  CHECK(session.native_handoff()->dropped_frames() == 8);
  CHECK_FALSE(session.native_handoff()->overflowed());

  const auto first_drop = session.poll_status();
  CHECK(first_drop.discontinuity);
  CHECK_FALSE(first_drop.overflowed);
  CHECK(first_drop.error_code == 0);

  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.is_active());
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.dropped_frames") == 8.0);
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 1.0);
    const auto spans = collector.spans_named("beatglass.capture.discontinuity");
    REQUIRE(spans.size() == 1);
    CHECK(spans[0].int_attrs.at("beatglass.capture.dropped_frames") == 8);
    CHECK(spans[0].bool_attrs.at("beatglass.capture.overflowed") == false);
    CHECK(spans[0].bool_attrs.at("beatglass.capture.discontinuity") == true);
  }

  // Subsequent polls without additional drops must not double-count.
  for (int i = 0; i < 3; ++i) {
    const auto quiet = session.poll_status();
    CHECK_FALSE(quiet.discontinuity);
    CHECK_FALSE(quiet.overflowed);
    CHECK(quiet.error_code == 0);
  }
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.dropped_frames") == 8.0);
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 1.0);
    CHECK(collector.spans_named("beatglass.capture.discontinuity").size() == 1);
  }

  // Trigger a second drop burst of 6 stereo frames (12 floats), then pop & push to recover
  // before polling; poll_status must emit the exact delta (+6 -> cumulative 14).
  const std::array<float, 12> six_frames{};
  CHECK_FALSE(session.on_process(six_frames, 18000, true, 68.0, true));
  CHECK(session.native_handoff()->dropped_frames() == 14);
  beatglass::coreaudio::CaptureBlock popped{};
  REQUIRE(session.pop_current(popped));
  REQUIRE(session.on_process(four_frames, 19000, true, 74.0, true));

  const auto second_drop = session.poll_status();
  CHECK(second_drop.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.dropped_frames") == 14.0);
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 2.0);
    const auto spans = collector.spans_named("beatglass.capture.discontinuity");
    REQUIRE(spans.size() == 2);
    CHECK(spans[1].int_attrs.at("beatglass.capture.dropped_frames") == 6);
  }

  // Restart into a new epoch: baseline dropped-frame counter resets to 0 and pre-first-push
  // polling emits no spurious discontinuity.
  session.stop();
  REQUIRE(session.restart(201, 48000, 2));
  CHECK(session.native_handoff()->dropped_frames() == 0);

  const auto after_restart = session.poll_status();
  CHECK(after_restart.usable());
  CHECK_FALSE(after_restart.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.dropped_frames") == 14.0);
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 2.0);
    CHECK(collector.spans_named("beatglass.capture.discontinuity").size() == 2);
  }

  // Drop 3 frames (smaller than the previous epoch's 14) to prove baseline reset worked.
  const std::array<float, 6> three_frames{};
  for (int i = 0; i < 15; ++i) {
    REQUIRE(session.on_process(three_frames, static_cast<std::uint64_t>(i + 1) * 1000, true,
                               static_cast<double>(i * 3), true));
  }
  CHECK_FALSE(session.on_process(three_frames, 16000, true, 45.0, true));
  CHECK(session.native_handoff()->dropped_frames() == 3);

  const auto post_restart_drop = session.poll_status();
  CHECK(post_restart_drop.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.dropped_frames") == 17.0);
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 3.0);
    const auto spans = collector.spans_named("beatglass.capture.discontinuity");
    REQUIRE(spans.size() == 3);
    CHECK(spans[2].int_attrs.at("beatglass.capture.dropped_frames") == 3);
  }
}

TEST_CASE("PipeWire sticky overflowed/exhausted edge-triggers telemetry once without spam") {
  LocalOtlpCollector collector;
  REQUIRE(collector.ok());
  ScopedOtlpEnv env(collector.endpoint());
  beatglass::telemetry::TelemetrySession otel(make_test_telemetry_config(collector.endpoint()));

  beatglass::pipewire::MonitorSession session;
  REQUIRE(session.start("sink-exhaust", 300, 48000, 2));
  REQUIRE(session.native_handoff() != nullptr);

  // Position the FIFO frame counter one frame below uint64_t::max(), accept one frame, then
  // latch CaptureFifo::exhausted_ on the next push.
  beatglass::pipewire::MonitorStreamTestAccess::set_next_frame(
      *session.native_handoff(), std::numeric_limits<std::uint64_t>::max() - 1);
  const std::array<float, 2> one_frame{0.25F, -0.25F};
  REQUIRE(session.on_process(one_frame, 1000, true, 0.0, true));
  CHECK_FALSE(session.native_handoff()->overflowed());

  CHECK_FALSE(session.on_process(one_frame, 2000, true, 1.0, true));
  CHECK(session.native_handoff()->overflowed());
  CHECK(session.native_handoff()->dropped_frames() == 0);

  // First poll observes the rising edge of overflowed and emits telemetry once.
  const auto edge = session.poll_status();
  CHECK(edge.overflowed);
  CHECK(edge.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.is_active());
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 1.0);
    CHECK_FALSE(collector.counter_value("beatglass.capture.dropped_frames").has_value());
    const auto spans = collector.spans_named("beatglass.capture.discontinuity");
    REQUIRE(spans.size() == 1);
    CHECK(spans[0].bool_attrs.at("beatglass.capture.overflowed") == true);
    CHECK(spans[0].int_attrs.at("beatglass.capture.dropped_frames") == 0);
  }

  // Subsequent polls still see sticky status.overflowed == true, but emit no additional telemetry.
  for (int i = 0; i < 4; ++i) {
    const auto sticky = session.poll_status();
    CHECK(sticky.overflowed);
    CHECK_FALSE(sticky.discontinuity);
    CHECK(sticky.error_code == 0);
  }
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 1.0);
    CHECK_FALSE(collector.counter_value("beatglass.capture.dropped_frames").has_value());
    CHECK(collector.spans_named("beatglass.capture.discontinuity").size() == 1);
  }

  // Restart clears the latched edge tracker so a new epoch can report a fresh overflow edge.
  session.stop();
  REQUIRE(session.restart(301, 48000, 2));
  CHECK_FALSE(session.native_handoff()->overflowed());
  beatglass::pipewire::MonitorStreamTestAccess::set_next_frame(
      *session.native_handoff(), std::numeric_limits<std::uint64_t>::max());
  CHECK_FALSE(session.on_process(one_frame, 3000, true, 0.0, true));
  CHECK(session.native_handoff()->overflowed());

  const auto second_edge = session.poll_status();
  CHECK(second_edge.overflowed);
  const auto second_sticky = session.poll_status();
  CHECK(second_sticky.overflowed);
  CHECK_FALSE(second_sticky.discontinuity);
  if (beatglass::telemetry::compiled_in()) {
    REQUIRE(otel.flush());
    CHECK(collector.counter_value("beatglass.capture.discontinuities") == 2.0);
    CHECK_FALSE(collector.counter_value("beatglass.capture.dropped_frames").has_value());
    CHECK(collector.spans_named("beatglass.capture.discontinuity").size() == 2);
  }
}
