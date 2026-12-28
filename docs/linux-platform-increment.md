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

- **Build / source identity:** branch `feat/linux-parity-pipewire-playback-overlay` (integrated commit `993fb9f8` plus final Linux playback/doc follow-up on this branch).
- **Host environment:** `manjaro-twopal` (Manjaro Linux, kernel `6.18.68-1-MANJARO` x86_64, GCC `16.2.1` / Clang `23.1.7`, Qt `6.12.1`, PipeWire `1.6.12`, PulseAudio `17.0`, ALSA `1.2.16.1`, `libsndfile 1.2.2`, `LayerShellQt 6.8.4`, `xcb-shape`, KWin Wayland `6.8.4`, dual displays `HDMI-A-1` + `DP-1`).
- **Evidence retention boundary:** temporary test/qualification outputs were generated in out-of-tree `/tmp/` build directories and are **not** committed as retained evidence bundles in the repository; they serve as development verification evidence only and do not close the issue #1 native exit gate under [docs/platform-qualification-status.md](platform-qualification-status.md).

### Exact commands and observed results

1. **Out-of-tree desktop & Linux platform builds (`slice-linux` CI flags and full desktop + analysis build):**
   ```sh
   cmake -S . -B /tmp/bg-ci-check-build -G Ninja -DBUILD_TESTING=ON \
     -DBEATGLASS_BUILD_SLICE=ON -DBEATGLASS_BUILD_DESKTOP=ON -DBEATGLASS_BUILD_PIPEWIRE=ON
   cmake --build /tmp/bg-ci-check-build -j$(nproc)
   cmake -S . -B /tmp/beatglass-qual-build -G Ninja -DBUILD_TESTING=ON \
     -DBEATGLASS_BUILD_SLICE=ON -DBEATGLASS_BUILD_DESKTOP=ON \
     -DBEATGLASS_BUILD_LIBRARY_PROTOTYPE=ON -DBEATGLASS_BUILD_DESKTOP_ANALYSIS=ON \
     -DBEATGLASS_BUILD_PIPEWIRE=ON
   cmake --build /tmp/beatglass-qual-build -j$(nproc)
   ```
   Both configurations built cleanly on Linux (`beatglass-desktop`, `beatglass-cli`, `pipewire_tests`, `linux_playback_tests`, `linux_dj_bridge_tests`, `linux_overlay_tests`, `screenshot_cli_tests`, `linux_pipewire_live_qual`, `theme_preferences_tests`, `live_presentation_tests`, `metadata_tests`); explicit `-DBEATGLASS_BUILD_PIPEWIRE=OFF` also verified PipeWire opt-out on Linux.
2. **Offscreen unit & contract tests (`ctest`):**
   ```sh
   ctest --test-dir /tmp/beatglass-qual-build --output-on-failure \
     -R 'pipewire|linux_playback|linux_dj_bridge|linux_overlay_controller|screenshot_cli|theme_preferences|live_presentation|metadata_worker|api_header_inventory|api_docs'
   ```
   **33/33 passed** on both `/tmp/beatglass-qual-build` and `/tmp/bg-ci-check-build` (`linux_playback.*` 6/6, `pipewire_tests`, PipeWire Python contracts, `linux_dj_bridge` 6/6, `linux_overlay_controller` 9 passed / 1 skipped offscreen, `screenshot_cli` 12/12, `theme_preferences`, `live_presentation`, `metadata_worker`, `api_header_inventory`, `api_docs_build_contract`).
3. **Native KDE Plasma Wayland overlay & screenshot CLI runs (`QT_QPA_PLATFORM=wayland`):**
   ```sh
   QT_QPA_PLATFORM=wayland /tmp/beatglass-qual-build/linux_overlay_tests
   QT_QPA_PLATFORM=wayland /tmp/beatglass-qual-build/screenshot_cli_tests
   QT_QPA_PLATFORM=wayland /tmp/beatglass-qual-build/beatglass-desktop \
     --screenshot /tmp/final-main-0s.png 00:00.00 \
     --screenshot /tmp/final-main-1s.png 00:01.00 \
     --screenshot-overlay /tmp/final-overlay-0s.png 00:00.00
   ```
   - `linux_overlay_tests`: **10/10 passed, 0 failed, 0 skipped**: verified live `zwlr_layer_shell_v1` `LayerOverlay` creation on KWin, `moveToScreen()` rebinding `zwlr_layer_surface_v1` across `wl_output`s with zero `screensChanged()` recursion, `setClickThrough(true)`/`false` (`wl_surface.set_input_region` empty region and `nil`), automatic click-through unlock on both `control.showMinimized()` (`!isExposed()`) and `control.hide()`, and `control_` destruction click-through safety.
   - `screenshot_cli_tests`: **12/12 passed, 0 failed, 0 skipped** on live KDE Plasma Wayland.
   - Multi-shot `--screenshot` + `--screenshot-overlay`: exited `0` with zero QML warnings/errors on stderr; `0s` and `1s` main-window captures were bit-identical (zero startup flicker), and standalone overlay capture rendered cleanly without clipping.
   - `QT_QPA_PLATFORM=xcb /tmp/beatglass-qual-build/linux_overlay_tests` also passed (**9 passed, 0 failed, 1 skipped** Wayland-only case under XWayland; not a substitute for a native X11 window-manager session).
4. **Live PipeWire + PulseAudio + ALSA + hotplug run (`tests/linux/pipewire_live_qualification.cpp`):**
   ```sh
   /tmp/beatglass-qual-build/linux_pipewire_live_qual /tmp/bg-final-transitions.json /tmp/bg-final-report.json
   python3 tests/pipewire/validate_pipewire_transition_evidence.py /tmp/bg-final-transitions.json
   ```
   - Discovered 4 live hardware sinks and detected the WirePlumber default sink (`alsa_output.pci-0000_0c_00.4.analog-stereo`).
   - Exercised all three native playback backends live (`open`, `write`, `pause`, `resume`, `close`): **PipeWire** (5 devices), **PulseAudio** (5 devices), and **ALSA** (48 devices).
   - Preliminary 4.46 s PipeWire sink-monitor capture (48 kHz stereo 120 BPM audio): 210 blocks (215,040 frames, 4.4587 s wall vs 4.4587 s audio), 210/210 valid host and graph timestamps, `21.333 ms` mean callback interval, `0.02 ppm` preliminary observed drift, live aubio `121.53 BPM`; live sink unload mid-stream observed `-EPIPE` (`-32`), cleared stale BPM, re-identified by unique `node.name` across serial change (`655 -> 694`), and reacquired Epoch 2 (163 blocks, `121.53 BPM`; `validate_pipewire_transition_evidence.py`: 41 events passed).
5. **API header coverage & `clang++` syntax checks:**
   ```sh
   python3 docs/api/check_headers.py
   python3 tests/unit/check_headers_test.py
   python3 tests/platform/check_api_docs_config.py
   clang++ -std=c++20 -fsyntax-only -Iinclude -Isrc/desktop src/desktop/platform/windows/capture.cpp
   clang++ -std=c++20 -fsyntax-only -Iinclude -Isrc/desktop src/desktop/platform/macos/endpoints.cpp
   ```
   All passed, and all **37** headers indexed in `docs/api/desktop.rst` plus all **23** headers indexed in `docs/api/audio.rst` parsed cleanly with `clang++ -x c++ -fsyntax-only -std=c++20`.

### Unrun checks

- **Warnings-as-errors Hawkmoth/Sphinx HTML documentation build (`sphinx-build -W --keep-going -b html -c docs/api ...`):** **not run** on this host (`sphinx-build` / Docker image not invoked in this pass; verified header index and `clang++ -fsyntax-only` parsing only).
- **Native Windows (MSVC / Win32 / WASAPI) and native macOS (AppKit / Core Audio) compilation and runtime tests:** **not run** on this Linux host (only `clang++ -fsyntax-only` was run on the portable Windows capture and macOS endpoint wrappers).
- **Dedicated GNOME Wayland (`gnome-shell` / `mutter`) and native X11 window-manager sessions:** **not run** on this host.

## Remaining open gates

Linux support remains **experimental** until all remaining gates are retained as verified bundles:
- Full **live clock-drift qualification gate** per [docs/platform-qualification-status.md](platform-qualification-status.md) (requiring retained buffer-size, queue-delay, clock-domain, and uncertainty measurements beyond the preliminary 4.48 s `0.02 ppm` observation).
- Dedicated **GNOME Wayland** (`gnome-shell` / `mutter`) session verification (`gnome-shell` / `mutter` is not installed on `manjaro-twopal`; GNOME fallback behavior is currently verified via unit test seam).
- Dedicated **native X11 window-manager** session verification (XWayland unit runs do not qualify a native X11 WM).
- Retained canonical evidence bundles and cross-platform Windows, macOS, and Linux release-readiness signoff under [docs/platform-qualification-status.md](platform-qualification-status.md).
