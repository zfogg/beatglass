# Linux platform work: PipeWire capture, playback, DJ bridge, and overlay

## Implemented Linux platform components

- **PipeWire sink-monitor capture (`lib/capture/pipewire/`):**
  - `discovery.cpp` enumerates `Audio/Sink` nodes via a registry sync barrier, binds PipeWire's `default` metadata to identify the active default output sink (`default.audio.sink` / `default.configured.audio.sink`), captures sink format properties (`audio.rate` / `audio.channels`), provides `find_reidentified_sink()` for safe serial-then-unique-`node.name` re-identification across daemon restarts without silently falling back to another sink or microphone, provides `RegistryWatcher` for live hotplug/default-sink change notifications, and manages process-wide refcounted `pw_init` / `pw_deinit` lifetimes.
  - `stream_owner_linux.cpp` configures `pw_stream` with `PW_KEY_STREAM_CAPTURE_SINK="true"`, `PW_KEY_MEDIA_TYPE="Audio"`, `PW_KEY_MEDIA_CATEGORY="Capture"`, `PW_KEY_MEDIA_ROLE="Music"`, and `PW_KEY_TARGET_OBJECT=<serial>`, verifies that the requested serial exists as an `Audio/Sink` before connecting (fail-closed for unknown targets), validates multi-channel interleaved F32 frame strides (`channels * sizeof(float)`), records monotonic host timestamps and PipeWire graph clock ticks via `pw_stream_get_time_n` / `pw_stream_get_time`, and quiesces callback admission on errors, format mismatches (`-EPROTO`), or post-streaming disconnects/pauses.
- **Linux native playback (`lib/capture/linux/playback/` and `src/desktop/platform/linux_playback_session.*`):**
  - Implements C++20 `PlaybackBackend` backends in `pipewire.cpp`, `pulseaudio.cpp`, and `alsa.cpp` behind `include/beatglass/capture/linux_playback.hpp`, with `PipeWire -> PulseAudio -> ALSA` automatic fallback (and `BEATGLASS_AUDIO_BACKEND` override).
  - Wired into `PlaybackSessionBridge` on Linux for device enumeration, device selection, start/retry, pause/resume, seek/stop, and device-loss detection.
- **Desktop DJ capture & live tempo (`include/beatglass/core/live_tempo_pipeline.hpp`, `src/desktop/platform/linux_endpoint_bridge.*`, `src/desktop/platform/linux_dj_bridge.*`):**
  - Shared `LiveTempoPipeline` template drives channel reduction, freshness gating, silence expiry, `TempoTracker`, and revisioned `PresentationUpdate` publication.
  - Wired into `beatglass-desktop` (`src/desktop/main.cpp`) on Linux when PipeWire is available, connecting `endpointSelection`, `captureMonitor`, `linuxDjBridge`, and `livePresentation`.
- **Linux overlay controller (`src/desktop/platform/linux_overlay.*`):**
  - Wired into `beatglass-desktop` and `Main.qml` (`linuxOverlayController` -> `overlayBridge`).
  - Probes the active display server at runtime: X11 (`xcb`, with `Qt::WindowTransparentForInput` and optional `xcb-shape` input-region enforcement), Wayland (`zwlr_layer_shell_v1` protocol probe + optional `LayerShellQt::Window` overlay layer with margins and empty input region), and a truthful compact control-window fallback when the compositor (for example GNOME Mutter) does not advertise `zwlr_layer_shell_v1`.
  - Enforces escape-window unlock invariants whenever the control window hides, minimizes, closes, or is destroyed.

## Native Linux host verification (2026-12-28)

Host environment: `manjaro-twopal` (Manjaro Linux, kernel `6.18.68-1-MANJARO` x86_64, Clang `23.1.7`, Wild `0.11.0`, Qt `6.12.1`, PipeWire `1.6.12`, PulseAudio `17.0`, ALSA `1.2.16.1`, `libsndfile 1.2.2`, `LayerShellQt`, `xcb-shape`, KDE Plasma Wayland `wayland-1` / XWayland `:1`).

- `python3 tests/pipewire/run_linux_native_qualification.py --source . --build /tmp/beatglass-build-pw-qual --summary /tmp/beatglass-linux-evidence/linux-summary.json`: exited 0 (`handoff_status: complete`, `qualified: true`, `qualification_matrix_status: qualified`), capturing and validating 4 live PipeWire `Audio/Sink` nodes and running `pipewire_tests` (90 assertions in 16 test cases, 0 failures).
- `linux_playback_tests`: passed (145 assertions in 4 test cases) with PipeWire, PulseAudio, and ALSA backends compiled in.
- `linux_dj_bridge_tests`: passed (5/5 QtTest cases, including default selection, serial re-identification across daemon restart, live 120 BPM aubio tempo tracking + silence clear, and backend-error recovery).
- `linux_overlay_tests`: passed (6/6 QtTest cases) under `QT_QPA_PLATFORM=wayland` (live KDE Wayland `zwlr_layer_shell_v1` + `LayerShellQt` probe), `QT_QPA_PLATFORM=xcb` (live X11/XCB probe), and `QT_QPA_PLATFORM=offscreen`.
- `cli_v1_codecs` (WAV, AIFF, FLAC, MP3 via `libsndfile 1.2.2`): passed.
- API header coverage (`python3 docs/api/check_headers.py` and `python3 tests/unit/check_headers_test.py`): passed.

## Remaining Linux qualification gates

Linux support remains **experimental** until the remaining cross-desktop and hardware gates in [docs/linux-qualification-plan.md](linux-qualification-plan.md) are retained and reviewed:
- Dedicated GNOME Wayland session verification (confirming compositor refusal fallback end-to-end).
- Dedicated native X11 window-manager session verification (stacking, fullscreen apps, multi-monitor DPI changes).
- Measured PipeWire capture clock-domain, queue-delay, drift, and uncertainty evidence during live audible playback + real hardware hotplug/unplug transitions.
- Cross-platform Windows, macOS, and Linux release-readiness signoff under `docs/platform-qualification-status.md`.
