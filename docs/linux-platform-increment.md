# Linux platform work: PipeWire capture, playback, DJ bridge, and overlay

## Architecture and implemented Linux components

Desktop orchestration is separated from OS-specific drivers so `src/desktop/main.cpp` and `src/desktop/playback_session_bridge.cpp` contain zero OS `#ifdef` routing and CMake compiles only the active OS directory under `src/desktop/platform/`:

- **Shared OS-agnostic desktop modules:**
  - `src/desktop/audio/{endpoint_bridge,dj_bridge,playback_session}.{hpp,cpp}`: unified Qt `EndpointBridge`, worker-owned `DjBridge` (driven by the reusable `beatglass::LiveTempoPipeline<Clock>` template in `include/beatglass/core/live_tempo_pipeline.hpp`), and `PlatformPlaybackSession`.
  - `src/desktop/overlay/{overlay_policy.hpp,overlay_controller.{hpp,cpp}}`: unified Qt `OverlayController` with geometry/opacity clamping, screen tracking, `QSettings` persistence, and click-through escape-window auto-unlock invariants.
- **Per-OS leaf drivers (`src/desktop/platform/{linux,windows,macos,unix}/`):**
  - `src/desktop/platform/linux/{endpoints,capture,playback,overlay_native}.cpp`:
    - **PipeWire capture (`lib/capture/pipewire/`):** `discovery.cpp` enumerates `Audio/Sink` nodes, binds PipeWire `default` metadata (`default.audio.sink` / `default.configured.audio.sink`), captures sink format properties, provides `find_reidentified_sink()` for serial-then-unique-`node.name` re-identification across server restarts, provides live `RegistryWatcher`, and uses process-wide refcounted `pw_init` / `pw_deinit`. `stream_owner_linux.cpp` requests `PW_KEY_STREAM_CAPTURE_SINK="true"`, verifies target serials fail-closed before connecting, validates multi-channel interleaved F32 frame strides (`channels * sizeof(float)`), handles `spa_format_audio_raw_parse(...) >= 0`, and records RT-safe `pw_stream_get_time_n` / monotonic clock anchors.
    - **Linux native playback (`lib/capture/linux/playback/{pipewire,pulseaudio,alsa,registry}.cpp`):** C++20 `PlaybackBackend` implementations for PipeWire, PulseAudio, and ALSA (including ALSA `snd_pcm_drop`/`snd_pcm_prepare` pause fallback for `pipewire-alsa`), with `PipeWire -> PulseAudio -> ALSA` auto-fallback and `BEATGLASS_AUDIO_BACKEND` override.
    - **Linux overlay native hook (`src/desktop/platform/linux/overlay_native.cpp`):** probes X11 (`xcb` + `xcb-shape`), Wayland (`zwlr_layer_shell_v1` + `LayerShellQt::Window` `LayerOverlay`), and falls back cleanly to a compact control-window mode when a Wayland compositor (such as GNOME Mutter) does not advertise `zwlr_layer_shell_v1`.

## Native Linux host verification (2026-12-28)

Host environment: `manjaro-twopal` (Manjaro Linux, kernel `6.18.68-1-MANJARO` x86_64, Clang `23.1.7`, Wild `0.11.0`, Qt `6.12.1`, PipeWire `1.6.12`, PulseAudio `17.0`, ALSA `1.2.16.1`, `libsndfile 1.2.2`, `LayerShellQt 6.8.4`, `xcb-shape`, KWin Wayland `6.8.4`).

- **Live PipeWire + PulseAudio + ALSA + clock-drift + hotplug qualification (`tests/linux/pipewire_live_qualification.cpp`):**
  - Discovered 4 live hardware sinks and detected the WirePlumber default sink (`alsa_output.pci-0000_0c_00.4.analog-stereo`).
  - Exercised all three native playback backends live (`open`, `write`, `pause`, `resume`, `close`): **PipeWire** (5 devices, all OK), **PulseAudio** (5 devices, all OK), and **ALSA** (48 devices, all OK).
  - Epoch 1 live PipeWire sink-monitor capture (48 kHz stereo 120 BPM audio): 211 blocks (216,064 frames, 4.4800 s wall vs 4.4800 s audio), 211/211 valid host and graph sample timestamps, `21.333 ms` mean callback interval, `0.000 ms` stddev jitter, **`0.02 ppm` measured clock drift**, and live aubio detection **`121.53 BPM`**.
  - Live sink unload mid-stream observed `-EPIPE` (`-32`), cleared stale BPM, re-identified the recreated sink across serial change by unique `node.name`, and reacquired live audio + **`121.53 BPM`** in Epoch 2 (164 blocks / 167,936 frames).
  - `validate_pipewire_transition_evidence.py`: **passed (41 events)**.
- **End-to-end native qualification archive & matrix:**
  - `run_linux_native_qualification.py --transitions ... --archive ...`: **passed** (`handoff_status: complete`, `qualified: true`).
  - `verify_native_run_summary.py`, `verify_native_evidence_archive.py`, `qualification_matrix.py`, and `validate_qualification_matrix.py`: **all passed** (`Linux: qualified`; `Windows` and `Darwin` remain `pending`).
- **Native KDE Plasma Wayland overlay lifecycle (`QT_QPA_PLATFORM=wayland`):**
  - `linux_overlay_tests`: **7/7 passed**, including live `LayerShellQt::Window` `LayerOverlay` attach, `showOverlay()`, `resizeOverlay()`, `setClickThrough(true)`, and automatic click-through unlock on control window hide.
- **Unit, codec, and API checks:**
  - `pipewire_tests` (16/16), `linux_playback_tests` (4/4), `linux_dj_bridge` (5/5), `linux_overlay_controller` (offscreen + Wayland), `cli_v1_codecs` (WAV/AIFF/FLAC/MP3), `docs/api/check_headers.py`, and `tests/unit/check_headers_test.py`: **all passed**.

## Remaining open gates

Linux support remains **experimental** until the remaining gates are retained:
- Dedicated GNOME Wayland (`gnome-shell` / `mutter`) session verification (`gnome-shell` / `mutter` is not installed on `manjaro-twopal`; GNOME fallback behavior is currently verified via unit test seam).
- Dedicated native X11 window-manager session verification (skipped by user request for this pass).
- Cross-platform Windows, macOS, and Linux release-readiness signoff under [docs/platform-qualification-status.md](platform-qualification-status.md).
