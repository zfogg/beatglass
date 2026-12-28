#include "audio/dj_bridge.hpp"
#include "audio/endpoint_bridge.hpp"
#include "beatglass/core/live_tempo_pipeline.hpp"
#include <QtTest/QtTest>
#include <cmath>
#include <deque>
#include <mutex>
#include <vector>

namespace {
class FakeCaptureBackend final : public beatglass::platform::CaptureBackend {
public:
  beatglass::platform::EndpointSnapshot enumerate(std::chrono::milliseconds) override {
    std::lock_guard<std::mutex> lock(mutex_);
    return snapshot_;
  }
  bool start(const std::string& endpoint_id, std::uint64_t epoch,
             std::uint32_t sample_rate, std::uint32_t channels) override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (endpoint_id.empty() || !epoch || !sample_rate || !channels) return false;
    endpoint_id_ = endpoint_id;
    epoch_ = epoch;
    active_ = true;
    error_code_ = 0;
    return true;
  }
  bool pop(beatglass::platform::CapturedPcmBlock& out) noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    while (!blocks_.empty()) {
      out = blocks_.front();
      blocks_.pop_front();
      if (active_ && out.epoch == epoch_) return true;
    }
    return false;
  }
  beatglass::platform::CaptureStatus poll_status() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    return beatglass::platform::CaptureStatus{active_, !active_, error_code_ != 0, false, error_code_};
  }
  void stop() noexcept override {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    blocks_.clear();
  }

  void set_snapshot(beatglass::platform::EndpointSnapshot snap) {
    std::lock_guard<std::mutex> lock(mutex_);
    snapshot_ = std::move(snap);
  }
  void trigger_error(int code) {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    error_code_ = code;
  }
  bool is_active() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_;
  }

private:
  mutable std::mutex mutex_;
  beatglass::platform::EndpointSnapshot snapshot_;
  std::deque<beatglass::platform::CapturedPcmBlock> blocks_;
  std::string endpoint_id_;
  std::uint64_t epoch_{};
  bool active_{false};
  int error_code_{0};
};
} // namespace

class LinuxDjBridgeTest final : public QObject {
  Q_OBJECT
private slots:
  void endpointBridgeSelectsDefaultAndReidentifiesAcrossRestart() {
    beatglass::platform::EndpointSnapshot current;
    current.endpoints = {
        {"10", "HDMI Audio", "alsa_output.hdmi", 48000, 2, false},
        {"20", "USB Headset", "alsa_output.headset", 48000, 2, true},
    };
    beatglass::desktop::EndpointBridge bridge(nullptr, [&] { return current; }, [] { return nullptr; });
    bridge.refresh();
    QCOMPARE(bridge.endpoints().size(), 2);
    QCOMPARE(bridge.selectedEndpoint(), QStringLiteral("20"));
    QCOMPARE(bridge.selectionLost(), false);
    QCOMPARE(bridge.status(), QStringLiteral("Ready"));

    // Simulate audio daemon restart where transient ID changes ("20" -> "99")
    // while persistent_name remains unique.
    current.endpoints = {
        {"11", "HDMI Audio", "alsa_output.hdmi", 48000, 2, false},
        {"99", "USB Headset", "alsa_output.headset", 48000, 2, true},
    };
    bridge.refresh();
    QCOMPARE(bridge.selectedEndpoint(), QStringLiteral("99"));
    QCOMPARE(bridge.selectionLost(), false);

    // Simulate actual hardware removal: must report selectionLost and never fall back silently.
    current.endpoints = {
        {"11", "HDMI Audio", "alsa_output.hdmi", 48000, 2, true},
    };
    bridge.refresh();
    QVERIFY(bridge.selectedEndpoint().isEmpty());
    QCOMPARE(bridge.selectionLost(), true);
    QCOMPARE(bridge.status(), QStringLiteral("Selection lost"));
  }

  void liveTempoPipelineTracks120BpmAndClearsOnSilence() {
    beatglass::LiveTempoPipeline pipeline("test-desktop-live");
    constexpr std::uint32_t rate = 44100;
    constexpr std::uint32_t channels = 2;
    constexpr std::uint32_t block_frames = 512;
    std::vector<float> buf(block_frames * channels, 0.0f);
    std::uint64_t frame = 0;
    std::uint64_t now_ns = 2000000000ULL;
    bool got_bpm = false;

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
    FakeCaptureBackend* raw_backend = nullptr;
    beatglass::platform::EndpointSnapshot snap;
    snap.endpoints = {{"77", "Main Output", "alsa_output.main", 48000, 2, true}};

    beatglass::desktop::DjBridge bridge(
        epochs, nullptr,
        [&]() -> std::unique_ptr<beatglass::platform::CaptureBackend> {
          auto b = std::make_unique<FakeCaptureBackend>();
          b->set_snapshot(snap);
          raw_backend = b.get();
          return b;
        },
        [&] { return snap; });

    QSignalSpy updates(&bridge, &beatglass::desktop::DjBridge::presentationUpdate);
    bridge.start();
    QTRY_VERIFY_WITH_TIMEOUT(raw_backend && raw_backend->is_active(), 2000);
    QTRY_COMPARE_WITH_TIMEOUT(bridge.status(), QStringLiteral("Monitoring"), 2000);

    raw_backend->trigger_error(-32);
    QTRY_VERIFY_WITH_TIMEOUT(updates.count() >= 1, 2000);
    const auto cleared = qvariant_cast<beatglass::PresentationUpdate>(updates.last().at(0));
    QVERIFY(!cleared.snapshot);

    bridge.stop();
    QTRY_COMPARE_WITH_TIMEOUT(bridge.status(), QStringLiteral("Stopped"), 2000);
  }
};

QTEST_GUILESS_MAIN(LinuxDjBridgeTest)
#include "dj_bridge_test.moc"
