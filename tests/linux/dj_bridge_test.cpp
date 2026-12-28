#include "linux_dj_bridge.hpp"
#include "linux_endpoint_bridge.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include <QtTest/QtTest>
#include <cmath>
#include <deque>
#include <mutex>
#include <vector>

namespace {
class FakeMonitorBackend final : public beatglass::pipewire::MonitorBackend {
public:
  beatglass::pipewire::Discovery enumerate(std::chrono::milliseconds) override {
    std::lock_guard<std::mutex> lock(mutex_);
    return discovery_;
  }
  bool start(const std::string&, std::uint64_t) override { return false; }
  bool start_stream(const std::string& serial, std::uint64_t epoch,
                    std::uint32_t sample_rate, std::uint32_t channels) override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (serial.empty() || !epoch || !sample_rate || !channels) return false;
    serial_ = serial;
    epoch_ = epoch;
    format_ = beatglass::pipewire::MonitorFormat{sample_rate, channels};
    active_ = true;
    error_code_ = 0;
    start_count_++;
    return true;
  }
  bool reacquire(const std::string& serial, std::uint64_t epoch,
                 std::uint32_t sample_rate, std::uint32_t channels) override {
    return start_stream(serial, epoch, sample_rate, channels);
  }
  bool restart_stream(std::uint64_t epoch, std::uint32_t sample_rate,
                      std::uint32_t channels) override {
    return start_stream(serial_, epoch, sample_rate, channels);
  }
  std::string selected_serial() const override {
    std::lock_guard<std::mutex> lock(mutex_);
    return serial_;
  }
  std::optional<beatglass::pipewire::MonitorFormat> selected_format() const noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    return format_;
  }
  std::uint64_t selected_epoch() const noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    return epoch_;
  }
  bool selected_active() const noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_;
  }
  bool accepts_epoch(std::uint64_t epoch) const noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_ && epoch != 0 && epoch == epoch_;
  }
  bool pop(beatglass::coreaudio::CaptureBlock& block) noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (blocks_.empty()) return false;
    block = blocks_.front();
    blocks_.pop_front();
    return true;
  }
  bool pop_current(beatglass::coreaudio::CaptureBlock& block) noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    while (!blocks_.empty()) {
      block = blocks_.front();
      blocks_.pop_front();
      if (active_ && block.epoch == epoch_) return true;
    }
    return false;
  }
  beatglass::pipewire::MonitorStatus poll_status() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    beatglass::pipewire::MonitorStatus st;
    st.active = active_;
    st.needs_restart = !active_;
    st.error_code = error_code_;
    st.serial = serial_;
    st.format = format_;
    st.epoch = epoch_;
    return st;
  }
  bool stop() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    return true;
  }
  void reset() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    serial_.clear();
    format_.reset();
    epoch_ = 0;
    blocks_.clear();
  }

  void set_discovery(beatglass::pipewire::Discovery d) {
    std::lock_guard<std::mutex> lock(mutex_);
    discovery_ = std::move(d);
  }
  void push_block(beatglass::coreaudio::CaptureBlock b) {
    std::lock_guard<std::mutex> lock(mutex_);
    blocks_.push_back(std::move(b));
  }
  void trigger_error(int code) {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    error_code_ = code;
  }
  int start_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return start_count_;
  }

private:
  mutable std::mutex mutex_;
  beatglass::pipewire::Discovery discovery_;
  std::deque<beatglass::coreaudio::CaptureBlock> blocks_;
  std::string serial_;
  std::optional<beatglass::pipewire::MonitorFormat> format_;
  std::uint64_t epoch_{};
  bool active_{false};
  int error_code_{0};
  int start_count_{0};
};
} // namespace

class LinuxDjBridgeTest final : public QObject {
  Q_OBJECT
private slots:
  void endpointBridgeSelectsDefaultAndReidentifiesAcrossRestart() {
    beatglass::pipewire::Discovery current;
    current.sinks = {
        {"10", "alsa_output.hdmi", "HDMI Audio", 48000, 2, false},
        {"20", "alsa_output.headset", "USB Headset", 48000, 2, true},
    };
    beatglass::linux_platform::EndpointBridge bridge(nullptr, [&] { return current; });
    bridge.refresh();
    QCOMPARE(bridge.endpoints().size(), 2);
    QCOMPARE(bridge.selectedEndpoint(), QStringLiteral("20"));
    QCOMPARE(bridge.selectionLost(), false);
    QCOMPARE(bridge.status(), QStringLiteral("Ready"));

    // Simulate PipeWire daemon restart where serial changes from "20" -> "99"
    // while the persistent node.name remains "alsa_output.headset".
    current.sinks = {
        {"11", "alsa_output.hdmi", "HDMI Audio", 48000, 2, false},
        {"99", "alsa_output.headset", "USB Headset", 48000, 2, true},
    };
    bridge.refresh();
    QCOMPARE(bridge.selectedEndpoint(), QStringLiteral("99"));
    QCOMPARE(bridge.selectionLost(), false);

    // Simulate actual hardware removal: must report selectionLost and never fall back silently.
    current.sinks = {
        {"11", "alsa_output.hdmi", "HDMI Audio", 48000, 2, true},
    };
    bridge.refresh();
    QVERIFY(bridge.selectedEndpoint().isEmpty());
    QCOMPARE(bridge.selectionLost(), true);
    QCOMPARE(bridge.status(), QStringLiteral("Selection lost"));
  }

  void liveTempoPipelineTracks120BpmAndClearsOnSilence() {
    beatglass::LiveTempoPipeline pipeline("test-linux-pipewire");
    constexpr std::uint32_t rate = 44100;
    constexpr std::uint32_t channels = 2;
    constexpr std::uint32_t block_frames = 512;
    std::vector<float> buf(block_frames * channels, 0.0f);
    std::uint64_t frame = 0;
    std::uint64_t now_ns = 2000000000ULL;
    bool got_bpm = false;

    // 6 seconds of crisp 120 BPM stereo impulses (every 0.5s = 22050 frames).
    for (int block = 0; block < 520; ++block) {
      for (std::uint32_t f = 0; f < block_frames; ++f) {
        const std::uint64_t pos = frame + f;
        const std::uint64_t phase = pos % 22050;
        const float sample = (phase < 400)
            ? 0.9f * std::sin(2.0f * 3.14159265f * 440.0f * static_cast<float>(phase) / rate)
            : 0.0f;
        buf[f * channels] = sample;
        buf[f * channels + 1] = sample;
      }
      beatglass::LiveCaptureChunk chunk;
      chunk.epoch = 1;
      chunk.first_frame = frame;
      chunk.host_time_ns = now_ns;
      chunk.host_time_valid = true;
      chunk.sample_rate = rate;
      chunk.channels = channels;
      chunk.samples = buf;
      QVERIFY(pipeline.ingest(chunk, now_ns));
      if (auto upd = pipeline.take_update(); upd && upd->snapshot && upd->snapshot->bpm) {
        got_bpm = true;
      }
      frame += block_frames;
      now_ns += 11609977ULL;
    }
    QVERIFY(got_bpm);
    QVERIFY(pipeline.bpm().has_value());

    // Feed >1 second of silence; estimate must clear and emit a revisioned clear update.
    std::fill(buf.begin(), buf.end(), 0.0f);
    bool cleared = false;
    for (int block = 0; block < 100; ++block) {
      beatglass::LiveCaptureChunk chunk;
      chunk.epoch = 1;
      chunk.first_frame = frame;
      chunk.host_time_ns = now_ns;
      chunk.host_time_valid = true;
      chunk.sample_rate = rate;
      chunk.channels = channels;
      chunk.samples = buf;
      QVERIFY(pipeline.ingest(chunk, now_ns));
      if (auto upd = pipeline.take_update(); upd && !upd->snapshot) cleared = true;
      frame += block_frames;
      now_ns += 11609977ULL;
    }
    QVERIFY(cleared);
    QVERIFY(!pipeline.bpm().has_value());
  }

  void djBridgeStartsMonitorsAndRecoversOnBackendError() {
    beatglass::SourceEpochAllocator epochs;
    FakeMonitorBackend* raw_backend = nullptr;
    beatglass::pipewire::Discovery snap;
    snap.sinks = {{"77", "alsa_output.main", "Main Output", 48000, 2, true}};

    beatglass::linux_platform::DjBridge bridge(
        epochs, nullptr,
        [&]() -> std::unique_ptr<beatglass::pipewire::MonitorBackend> {
          auto b = std::make_unique<FakeMonitorBackend>();
          b->set_discovery(snap);
          raw_backend = b.get();
          return b;
        },
        [&] { return snap; });

    QSignalSpy updates(&bridge, &beatglass::linux_platform::DjBridge::presentationUpdate);
    bridge.start();
    QTRY_VERIFY_WITH_TIMEOUT(raw_backend && raw_backend->selected_active(), 2000);
    QTRY_COMPARE_WITH_TIMEOUT(bridge.status(), QStringLiteral("Monitoring"), 2000);

    raw_backend->trigger_error(-EPIPE);
    QTRY_VERIFY_WITH_TIMEOUT(updates.count() >= 1, 2000);
    // The bridge must deliver a revisioned clear after backend error.
    const auto cleared = qvariant_cast<beatglass::PresentationUpdate>(updates.last().at(0));
    QVERIFY(!cleared.snapshot);

    bridge.stop();
    QTRY_COMPARE_WITH_TIMEOUT(bridge.status(), QStringLiteral("Stopped"), 2000);
  }
};

QTEST_GUILESS_MAIN(LinuxDjBridgeTest)
#include "dj_bridge_test.moc"
