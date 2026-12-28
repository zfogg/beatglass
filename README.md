# Beatglass

<p align="center"><strong>Desktop music analysis and DJ monitoring, in one focused workspace.</strong></p>

<p align="center">
  <img src="images/screenshots/library.png" alt="Beatglass Library with analyzed tracks" width="49%" />
  <img src="images/screenshots/track-analysis.png" alt="Beatglass track analysis details" width="49%" />
  <img src="images/screenshots/dj-mode.png" alt="Beatglass DJ monitoring mode" width="49%" />
  <img src="images/screenshots/overlay-context.png" alt="Beatglass floating overlay over a DJ workspace" width="49%" />
</p>

These four screens are the current v1 prototype renderings: the desktop library, track analysis, DJ monitoring, and floating overlay. They are illustrative design-system renders, not native-platform qualification evidence. See [`design/v1`](design/v1/) for the source, states, tokens, and reproducible Playwright renderer. The overlay design-system evidence gallery is [latest overlay evidence gallery on `main`](https://github.com/zfogg/beatglass/blob/main/docs/overlay-design-gallery.md); it indexes the committed workflow/component renderings and native screenshot qualification states.

The v2 screen map is documented in [`docs/v2-status.md`](docs/v2-status.md). It separates implemented native GUI slices (Library, FFT, add-folder, DJ, output recovery) from design-only CLI surfaces (live, Library, command palette, Settings). The v2 token contract is in [`design/v2`](design/v2/); v2 screenshot paths and exact local checks are recorded in that status page.

Decoder snapshot validation is fail-closed: a retry is eligible only when the persisted `decoder_snapshot` is non-empty and matches the active decoder identity. Empty legacy snapshots and mismatched snapshots are rejected; they must be re-analyzed to establish fresh provenance.

`decoder_snapshot` is a compatibility anchor for retryable analysis. A persisted run may be resubmitted only when its snapshot matches the active decoder/configuration contract; legacy rows with an empty snapshot are rejected conservatively until re-analysis establishes fresh metadata.

Retryable analysis storage schema v2 persists `source_path` and `decoder_snapshot` beside content/engine/configuration/mode identity. The recovery bridge uses these fields for metadata-gated coordinator resubmission; missing or mismatched metadata remains a rejection.

Beatglass is a local desktop music analysis application with a Library for analyzing files and a DJ mode that monitors a selected system output and displays live musical estimates. The integrated prototype now includes the desktop shell, source-attributed analysis lifecycle, bounded batch submission, source-PCM waveform/FFT views, DJ evidence/reacquisition states, and platform recovery contracts. End-to-end persistence, playback, native capture, and full native qualification remain in progress.

The implementation is C++20. C callers can interoperate today through the
documented CLI/process boundary; a stable C ABI adapter is not yet shipped.
Objective-C callers can invoke that boundary from `.m`, while
Objective-C++ callers can bridge to C++ headers from `.mm`. ABI stability is
not yet promised.

Minimal C integration (using the installed C adapter) looks like:

```c
#include <stdlib.h>

int main(void) {
    return system("beatglass-cli --json song.wav");
}
```

The intended stack is C++20, CMake, Qt 6 Quick, SQLite, aubio and Essentia, with PipeWire, Core Audio taps and WASAPI loopback for Linux, macOS and Windows respectively. Dependency availability, versions and licenses must be verified before selection. No account or network service should be required at runtime.

## Current status and prerequisites

This repository is beyond initial groundwork but is not yet a completed v1. Shared contracts, CTest coverage, the Qt desktop shell, analysis lifecycle controls, queue capacity reporting, visualization modes, and truthful recovery states are integrated incrementally; see [progress](docs/progress.md) and [decisions](docs/decisions.md). Native audio, overlay, and full workflow qualification remain pending and are not inferred from headless tests.

Production implementation belongs in `src/` for applications and `lib/` for reusable libraries, with library headers in `include/beatglass/`, tests and fixtures in `tests/`, and documentation in `docs/`. See issue #1 for the complete specification, acceptance criteria and phased execution plan.

The desktop shell currently exposes six persisted appearance themes (Light, Dark, High contrast, Purple, Blue, and Yellow) plus a reduced-motion preference; native QML palette values are aligned with the `design/v1` tokens, while native desktop qualification remains pending.

The current `main` branch includes the bounded analysis queue and retry lifecycle, cache lookup and persisted recovery controls, source-PCM waveform/FFT controls, selectable themes and accessible preference/overlay recovery controls, DJ evidence/reacquisition messaging, and Windows endpoint-loss recovery. These are implemented slices, not a v1 completion claim: native capture, playback integration, complete cross-platform persistence qualification, and interactive qualification remain open.

## Build and test the groundwork

Install a C++20 compiler, CMake 3.24 or newer, and Git/network access for the pinned Catch2 download. From the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

For a targeted build, build the aggregate test target first so every
CTest-discovered executable exists:

```sh
cmake --build build --target beatglass_all_tests --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

The default builds the dependency-light foundation tests. To build the CLI and desktop prototype, install aubio, libsndfile, SQLite, and Qt 6 development packages and configure with `-DBEATGLASS_BUILD_SLICE=ON -DBEATGLASS_BUILD_DESKTOP=ON`. For the issue #4320 terminal prototype, enable the vcpkg `tui` feature and configure with `-DBEATGLASS_BUILD_SLICE=ON -DBEATGLASS_BUILD_TUI=ON`; run `beatglass-tui [audio-folder]` to browse local files and launch real analysis. For example on Ubuntu 22.04:

```sh
sudo apt-get install libaubio-dev libsndfile1-dev qt6-declarative-dev libgl1-mesa-dev qml6-module-qt-labs-folderlistmodel qml6-module-qttest qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-dialogs qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtquick-templates qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript
cmake -S . -B build -DBUILD_TESTING=ON -DBEATGLASS_BUILD_SLICE=ON -DBEATGLASS_BUILD_DESKTOP=ON -DBEATGLASS_TEST_V1_CODECS=OFF
cmake --build build
ctest --test-dir build --output-on-failure
./build/beatglass-cli /path/to/file.wav
./build/beatglass-desktop
```

For Windows the experimental CLI was built with MSVC and vcpkg's `aubio[core]` and `libsndfile[core]` packages by passing `-DCMAKE_PREFIX_PATH=<vcpkg>/installed/x64-windows` and the options above; use matching Debug or Release configuration for build and CTest. An experimental LLVM/Clang toolchain can also be installed with Scoop (`scoop install llvm`) and selected through CMake's `-T ClangCL` generator toolset or an explicit `CMAKE_CXX_COMPILER`; this is a development option, not a pinned qualification environment. Ubuntu 22.04 ships a libsndfile older than the 1.1.0 MP3 support baseline; this example skips the v1 codec integration test and is not format qualification. This system-installed dependency setup is not pinned and these are development instructions, not a release recipe; the experimental manifest pins a separate configuration below. The CLI accepts one file, prints an aubio estimate or unknown, and never modifies the input. The Library page displays basic decoded metadata; it does not launch analysis. The DJ page exposes experimental system-output monitoring where the active OS capture backend is enabled (for example Linux PipeWire or Windows WASAPI loopback), and reports capture as unavailable when built without a capture backend. On macOS it also exposes an experimental overlay; its native behavior is unqualified and described in [macOS overlay status](docs/macos-overlay.md). The native evidence procedure is [the macOS qualification checklist](docs/macos-qualification.md). Actual support depends on decoder build options. No GUI, capture or overlay has been qualified on any platform.

On Linux, `-DBEATGLASS_BUILD_PIPEWIRE=ON` (auto-detected when `libpipewire-0.3` is installed) enables PipeWire sink-monitor discovery/capture and wires Linux endpoint selection and live DJ tempo monitoring into `beatglass-desktop`; Linux native playback additionally supports PipeWire, PulseAudio (`libpulse-dev`), and ALSA (`libasound2-dev`), and `OverlayController` probes X11 (`libxcb-shape0-dev`) and Wayland `zwlr_layer_shell_v1` (`LayerShellQt`) with a compact control-window fallback when overlay capability is unavailable (for example on GNOME Wayland). Linux support remains experimental while GNOME Wayland, native X11 WM, and full live clock-drift qualification gates (including buffer, queue-delay, clock-domain, and uncertainty evidence) remain open; see [Linux platform status](docs/linux-platform-increment.md).

The shipped `beatglass-cli` and `beatglass-music-cli` report decoder/analysis
failures on stderr with an `error: ` prefix and exit with status 1;
argument/usage errors exit with status 2.

## Qualification evidence index

Use [progress](docs/progress.md) for the implementation ledger and open work,
[platform qualification status](docs/platform-qualification-status.md) for the
current evidence boundary and remaining gates, and the platform handoff plans
for [Windows](docs/windows-qualification.md), [macOS](docs/macos-qualification.md),
and [Linux](docs/linux-qualification-plan.md). Portable checks prepare these
handoffs; they do not substitute for retained native evidence.

Portable evidence boundary checks:

```text
python tests/platform/check_cli_evidence_status.py
python tests/platform/check_progress_cli_evidence.py
python tests/platform/check_qualification_index.py
```

## Command-line and qualification-tool options

The following reference is generated from the authoritative parsers in
`src/cli/main.cpp`, `src/desktop/main.cpp`, and `tests/platform/*.py`. Paths
are read-only unless an option explicitly names an output; tools fail closed
with a nonzero exit status and report errors on stderr.

### Binary command-line flags

These are the only options accepted by the shipped `beatglass-cli` and
`beatglass-desktop` binaries. They are separate from the developer and
qualification-script flags below.

Usage: `beatglass-cli [--help] [--version] [--show-colors|--preview-colors|--reset-colors] [--replay] [--json] [--low-color <#rrggbb>] [--mid-color <#rrggbb>] [--high-color <#rrggbb>] [--] <audio-file>`.
The music analysis binary uses `beatglass-music-cli [--help] [--version] <audio-file>`.

| Binary | Argument | Meaning |
| --- | --- | --- |
| `beatglass-cli` | `<audio-file>` (required) | Analyze one audio file without modifying it. |
| `beatglass-cli` | `--help`, `-h` | Print usage and exit successfully. |
| `beatglass-cli` | `--version`, `-V` | Print the project version and exit successfully. |
| `beatglass-music-cli` | `--version`, `-V` | Print the project version and exit successfully. |
| `beatglass-music-cli` | `--help`, `-h` | Print usage and exit successfully. |
| `beatglass-cli` | `--replay <file>` | Run causal replay without real-time pacing. |
| `beatglass-cli` | `--json` | Emit one JSON result, or JSON Lines when combined with `--replay`. |
| `beatglass-cli` | `--show-colors`, `--preview-colors` | Print the effective low/mid/high visualization colors without requiring an audio file; combine with `--json` for a machine-readable object. |
| `beatglass-cli` | `--reset-colors` | Print the GUI-parity default visualization colors (`#38bdf8`, `#a78bfa`, `#f472b6`) without requiring an audio file. |
| `beatglass-cli` | `--` | End option parsing so a filename beginning with `-` is accepted. |
| `beatglass-desktop` | `--help`, `-h` | Print desktop CLI usage and exit successfully. |
| `beatglass-desktop` | `--database <path>` | Select the SQLite storage path; the first occurrence wins. |
| `beatglass-desktop` | `--screenshot [<path>] [<MM:SS.F>]` | **Debug builds only** (disabled in `Release`/`RelWithDebInfo`/`MinSizeRel`). Capture the rendered main window as a PNG file, print each saved path to stdout, and exit. May be repeated with unique output paths and unique per-target `MM:SS.F` delays (minutes:seconds.fractional-seconds, 1–9 digits, e.g. `00:00.00` or `00:02.50`); also accepts `--screenshot=<path> [<MM:SS.F>]` and `--screenshot <MM:SS.F>`. Enforces `.png` output only (appends `.png` if omitted; rejects non-`.png` extensions) and defaults to the shell cwd or OS screenshots folder. |
| `beatglass-desktop` | `--screenshot-overlay [<path>] [<MM:SS.F>]` | **Debug builds only** (disabled in `Release`/`RelWithDebInfo`/`MinSizeRel`). Show and capture the rendered DJ overlay window as a PNG file using the same path, delay, repeat, and `.png`-only rules as `--screenshot`. May be combined with `--screenshot` (including at the same timestamp into distinct files). |

Unknown options, missing values, duplicate `--replay`/`--json`, and a missing
`<audio-file>` return status 2 and print usage/error text to stderr. `--json`
and `--replay` may be combined. The desktop binary passes unrelated arguments
through to Qt after consuming `--database`.

### Developer and qualification-script flags

The following options belong to repository tools and are not accepted by the
shipped binaries.

| Command | Option | Default / values | Behavior and interactions |
| --- | --- | --- | --- |
| `beatglass-cli` | `<audio-file>` | required positional path | Analyzes one input; the input is never modified. |
| `beatglass-cli` | `--replay <file>` | off | Emits incremental causal estimates without real-time pacing; may end with a partial JSON-Lines stream on error. |
| `beatglass-cli` | `--json` | off | Emits one JSON result, or JSON Lines with `--replay`; `bpm` may be `null`. |
| `beatglass-cli` | `--` | none | Ends option parsing so an input beginning with `-` is treated as a path. |
| `beatglass-desktop` | `--database <path>` | application default | Selects the SQLite storage path; the first occurrence wins and later arguments are passed to Qt. |
| `beatglass-desktop` | `--screenshot [<path>] [<MM:SS.F>]` | shell cwd or OS screenshots dir | **Debug builds only** (disabled in `Release`/`RelWithDebInfo`/`MinSizeRel`). Captures the main window as PNG, prints each saved path to stdout, and exits; repeatable with unique paths and per-target `MM:SS.F` delays, accepts `--screenshot=<path> [<MM:SS.F>]` and `--screenshot <MM:SS.F>`, and enforces `.png` only. |
| `beatglass-desktop` | `--screenshot-overlay [<path>] [<MM:SS.F>]` | shell cwd or OS screenshots dir | **Debug builds only** (disabled in `Release`/`RelWithDebInfo`/`MinSizeRel`). Shows and captures the DJ overlay window as PNG using the same path, delay, repeat, and `.png`-only rules as `--screenshot`; may be combined with `--screenshot` at the same delay into distinct files. |

Unknown CLI options, missing values, duplicate `--replay`/`--json`, and a
missing audio path exit with status 2. `--json` and `--replay` may be combined.

### Readiness, evidence, and release tools

| Tool | Positional arguments | Options (default) |
| --- | --- | --- |
| `check_evidence_readiness.py` | `--status`, `--bundles` (both required) | `--report` (none), `--max-age-hours` (168; must be positive), `--max-report-bytes` (16 MiB), `--json` (off) |
| `generate_readiness_report.py` | `bundles output` | `--max-report-bytes` (16 MiB), `--json` (off) |
| `run_readiness_handoff.py` | `bundles output` | `--status`, `--max-age-hours` (168), `--check-docs`, `--consume`, `--native-output`, `--native-platform {windows,macos,linux}`, `--review-output`, `--require-ready`, `--review-json`, `--consume-review`, `--decision-output`, `--native-review-output`, `--native-reviewer` |
| `ingest_qualification_artifacts.py` | `root output` | `--max-artifact-bytes` (1 GiB), `--max-manifest-bytes` (16 MiB), `--max-entries` (1000), `--max-total-artifact-bytes` (8 GiB), `--json` |
| `verify_evidence_bundle.py` | `--root`, `--manifest` (both required) | `--max-artifact-bytes` (1 GiB), `--max-manifest-bytes` (16 MiB), `--max-entries` (1000), `--max-total-artifact-bytes` (8 GiB), `--json` |
| `validate_readiness_report.py` | `report` | `--bundles` (none; enables retained-bundle verification) |
| `consume_readiness_handoff.py` | `report` | none |
| `consume_review_packet.py` | `packet` | `--report` (none) |
| `consume_review_bundle.py` | `bundle` | `--report-name` (`readiness-report.json`), `--packet-name` (`review.json`) |
| `review_readiness_handoff.py` | `report output` | `--require-ready`, `--json-output` (none) |
| `review_release_decision.py` | `bundle output` | none |
| `review_native_evidence.py` | `report reviewer output` | none |
| `retain_review_bundle.py` | `report packet destination` | none |
| `promote_review_bundle.py` | `source destination` | none |
| `record_release_signoff.py` | `decision reviewer output` | none |
| `prepare_release_bundle.py` | `report packet retained release` | `--signoff` (none; when present, required and verified) |
| `verify_release_manifest.py` | `release_root` | `--signoff` (none; requires and verifies manual signoff when present) |
| `verify_release_bundle.py` | `release_root` | none |

The readiness chain is intentionally ordered: ingest/retain evidence, run the
handoff, review/consume the decision, record signoff, promote, then verify the
manifest and final release bundle. `--require-ready` and `--consume-review`
are conservative gates; they do not replace native platform evidence.

### PipeWire and qualification helper flags

The Linux/native helper scripts are also user-facing and are covered by the
same reference:

| Tool | Flags |
| --- | --- |
| `tests/pipewire/check_linux_native_prerequisites.py` | `--report <path>` |
| `tests/pipewire/run_linux_native_qualification.py` | `--source <path>` (repository root), `--build <path>` (`build-pipewire`), `--summary <path>`, `--transitions <path>`, `--archive <path>`, `--capture-plan <path>`; `--archive` requires `--summary` |
| `tests/pipewire/qualification_matrix.py` | `--summary <path>` |
| `tests/pipewire/validate_qualification_artifacts.py` | `--json` |
| `tests/platform/verify_evidence_bundle.py` | `--root`, `--manifest`, `--max-artifact-bytes`, `--max-manifest-bytes`, `--max-entries`, `--max-total-artifact-bytes`, `--json` |
| `tests/platform/validate_readiness_report.py` | `--bundles` |
| `tests/platform/verify_release_manifest.py` | `--signoff` |

`--report`, `--summary`, `--transitions`, `--archive`, and `--capture-plan`
write evidence only when their parent workflow reaches that stage. PipeWire
qualification remains pending until a real native host run supplies the
artifacts; `--json` changes output format and does not claim qualification.

### CMake configuration flags

The documented CMake feature switches are `-DBUILD_TESTING=ON`,
`-DBEATGLASS_BUILD_SLICE=ON`, `-DBEATGLASS_BUILD_DESKTOP=ON`,
`-DBEATGLASS_BUILD_PIPEWIRE=ON`, `-DBEATGLASS_BUILD_TONAL_SPIKE=ON`,
`-DBEATGLASS_BUILD_MUSIC_REPLAY=ON`,
`-DBEATGLASS_BUILD_LIBRARY_PROTOTYPE=ON`,
`-DBEATGLASS_BUILD_LIBRARY_FINGERPRINT=ON`,
`-DBEATGLASS_FETCH_SQLITE3=ON`, and `-DBEATGLASS_TEST_V1_CODECS=OFF`.
These are experimental build switches, not runtime CLI flags; combine only
the options described by each section above.

On Windows, Scoop's main bucket can be made explicit before installing the
experimental LLVM toolchain:

```powershell
scoop bucket add main
scoop install llvm
clang --version
clang-cl --version
cmake -S . -B build-clang -G "Visual Studio 17 2022" -A x64 -T ClangCL
```

The compiler selection and Scoop package are development conveniences, not a
cross-platform qualification result or a pinned release toolchain.

### Complete repository flag inventory

The repository also invokes downstream tool flags while running qualification
helpers. They are intentionally documented here so copy/paste commands are
auditable: `--backend-*` (CMake backend selector), `--cflags`, `--libs`,
`--modversion`, and `--exists` belong to `pkg-config`; `--show-only` and
`--no-tests` belong to CTest discovery; `--output-junit`, `--timeout`, and
`--version` are native-test runner options; `--output-on-failure` and
`--test-dir` are CTest options; `--keep-going` belongs to Sphinx; and
`--variable` belongs to the CMake metadata helper. These are downstream tool
options, not Beatglass parser flags, but they are part of the reproducible
qualification commands. The repository-wide checker below verifies that this
entire set, plus every Beatglass-defined flag, remains visible in this file.
The native matrix helper also accepts `--record` when recording a qualification
attempt; it is distinct from the evidence `--report` output.

## API documentation

The [published documentation site](https://zfogg.github.io/beatglass/) combines three documentation tools:

- [MyST](https://myst-parser.readthedocs.io/) keeps the project, engineering, qualification and design documents in Markdown while giving Sphinx navigation, search and cross-links.
- [Hawkmoth](https://hawkmoth.readthedocs.io/) extracts documented declarations from the provisional library and private `src/` and `lib/` C++ interfaces.
- [Sphinx](https://www.sphinx-doc.org/) assembles both sources into one searchable site. The site uses a custom dark theme with pastel mint, lavender and peach accents, plus a styled green scrollbar.

Indexing a private header does not install it. Check header coverage with `python docs/api/check_headers.py` and `python tests/unit/check_headers_test.py`. Build the same Linux container used by CI from the repository root (Docker required):

```sh
docker build -f docs/api/Dockerfile -t beatglass-docs .
docker run --rm -v "$PWD:/work" beatglass-docs sphinx-build -W --keep-going -b html -c docs/api . /work/build/docs/html
```

Open `build/docs/html/index.html`. On Windows PowerShell, use `${PWD}` in the volume argument. Python dependencies, the base image, and direct Clang, Python, pkg-config and Qt packages are pinned. Ubuntu transitive packages still come from live repositories; archived packages may be needed if pinned versions disappear. Pull requests validate the build; pushes to main deploy it through GitHub Pages when Pages is configured for GitHub Actions. The documentation does not establish native platform qualification or API stability.
### Pinned development dependencies (experimental)

`vcpkg.json` pins the registry baseline and requests aubio without its tool dependencies and libsndfile with FLAC/Vorbis/Opus and MPEG features. Set `VCPKG_ROOT` to a vcpkg checkout containing the baseline, then run `cmake --preset vcpkg-core`, `cmake --build --preset vcpkg-core`, and `ctest --preset vcpkg-core`. The optional `vcpkg-desktop` preset enables the manifest's Qt feature. These presets are not yet verified across all platforms or configurations and do not establish a release distribution or codec coverage. Codec integration tests are enabled by default; set `-DBEATGLASS_TEST_V1_CODECS=OFF` only for a development system whose libsndfile lacks those codecs, and do not count that as format qualification. The CLI also accepts `--replay <file>` to print incremental estimates after observed blocks, without real-time pacing. See [contracts and handoff](docs/contracts.md), the [provisional PipeWire status contract](docs/pipewire-status-contract.md), and the [Linux qualification plan](docs/linux-qualification-plan.md).

The [Phase 0 gate audit](docs/phase0-gate.md) records the coordinator's acceptance for starting Phase 1 and remaining gaps. The current experimental shell is not the full application.

See the [platform qualification status](docs/platform-qualification-status.md) for executable preparation checks and the native gates that remain open on Windows, macOS, and Linux. Its versioned readiness report (`readiness_report_schema: 1`) is fail-closed: incomplete or unrun scenarios produce `PENDING`/a nonzero checker result, and the report cannot promote the repository's explicitly experimental support language without actual native desktop, audio, and overlay evidence.

The executable handoff path is: ingest native script output with `tests/platform/ingest_qualification_artifacts.py`, run `tests/platform/run_readiness_handoff.py` to generate and validate the report, then consume it with `tests/platform/consume_readiness_handoff.py`. These tools preserve `PENDING` until native evidence is reviewed; portable tests and dry runs do not qualify hardware.

For an acceptance review, add `--review-output review.md --require-ready` to the handoff command. It exports the human checklist and fails closed while any native gate remains pending.

For automated review, pair `--review-json review.json --consume-review --decision-output decision.json` with the same handoff command; the versioned packet consumer validates the exported review artifact and writes a conservative `ACCEPTED`/`PENDING` decision before release automation can proceed. Native evidence remains required for acceptance.

The standalone decision consumer is `tests/platform/review_release_decision.py <bundle-root> <decision.json>` for already-retained canonical bundles.

Release automation may promote only an accepted bundle with `tests/platform/promote_review_bundle.py <bundle-root> <release-root>`. The command refuses `PENDING` decisions, leaves the release destination untouched, writes `release-manifest.json` with the promoted report and packet SHA-256 values, and verifies that manifest before reporting success.
Downstream release jobs should verify that artifact with `tests/platform/verify_release_manifest.py <release-root> --signoff signoff.json` before publishing; any changed, missing, or unsigned file fails closed.
The final release-directory check is `tests/platform/verify_release_bundle.py <release-root>`; it requires the retained signoff and verifies the complete report/packet/manifest/signoff set together.
Native review owners can record the remaining qualification assessment with `tests/platform/review_native_evidence.py <report.json> <reviewer> <native-review.json>`; incomplete scenarios remain `PENDING` and are listed as blockers.
The handoff command can emit the same assessment with `--native-review-output native-review.json --native-reviewer <reviewer>`, keeping the report and qualification review artifacts from one run.
The one-command workflow `tests/platform/prepare_release_bundle.py <report.json> <review.json> <retained-root> <release-root> --signoff signoff.json` runs retention, decision, promotion, and dual-hash signed manifest verification in order, then retains `signoff.json` beside the release artifacts; pending native evidence or mismatched human approval stops before release output.
After an accepted decision, record manual release ownership with `tests/platform/record_release_signoff.py <decision.json> <reviewer> <signoff.json>`; the signoff binds both report and review-packet hashes, and pending decisions cannot receive a signoff.
The signed release checklist is therefore: retain the pair, emit the decision, record signoff, run the signed `prepare_release_bundle.py` workflow, and verify the dual-hash manifest before publication.

## Qt 6.8.3 prebuilt desktop preset

With a clean vcpkg root and the selected Qt 6.8.3 SDK, set `VCPKG_ROOT` to the pinned vcpkg checkout and `BEATGLASS_QT_ROOT` to the SDK's compiler-specific directory (the directory containing `lib/cmake/Qt6`). From a fresh build directory run:

```sh
cmake --preset prebuilt-qt-desktop
cmake --build --preset prebuilt-qt-desktop
ctest --preset prebuilt-qt-desktop
```

On Windows with Visual Studio, add `-G "Visual Studio 17 2022" -A x64` to the configure command. The SDK must match the compiler and target architecture. The preset enforces version 6.8.3 and uses the core vcpkg manifest; do not enable its `desktop` feature or point it at an install tree containing a different Qt version. The source-building `vcpkg-desktop` preset remains experimental. This is a development proposal, not a finished cross-platform package or fully hashed artifact lock; acquisition, platform and license caveats are in [decisions](docs/decisions.md).

The optional [tonal worker experiment](docs/tonal-experiment.md) requires Essentia and is not connected to product analysis.

File replay uses the proposed worker-owned `CausalTempoReplay` block interface. It accepts arbitrary interleaved chunk sizes, buffers partial 512-frame hops, and reports accepted and analyzed exclusive boundaries separately. An incomplete final hop is not analyzed. Live capture and the library snapshot job are not connected yet.

The optional [tonal worker experiment](docs/tonal-experiment.md) requires Essentia and is not connected to product analysis.

The experimental worker-only aubio beat tracker is not connected to the CLI or snapshots; see [progress](docs/progress.md) for its timing and qualification limits.

## Experimental combined file and block replay

With `BEATGLASS_BUILD_SLICE=ON`, `BEATGLASS_BUILD_TONAL_SPIKE=ON`, and `BEATGLASS_BUILD_MUSIC_REPLAY=ON`, the optional `beatglass-music-cli <file>` emits JSON Lines from actual aubio and Essentia analysis. `beat` records carry a source epoch, event frame and exclusive observed boundary. `tonal` records carry a half-open chord-analysis window, an optional earlier `rolling_key_from` boundary for the rolling key evidence, and `rolling_key`/`local_chord` labels or null. Beat strength is null because this tracker does not provide one; tonal strengths are uncalibrated and null when unavailable. These overlapping windows are not chord segments, and a rolling key is not a track-level key. `state` records report lifecycle changes; consumers should clear prior labels on silence or reacquisition. The final `result` records tempo, latest tonal labels and observed/analyzed boundaries; a failure can leave a partial stream and exits nonzero. The source file is not modified. This is a fast, causal replay without playback pacing, a calibrated model or release qualification.

The same `CausalMusicReplay` consumes worker-delivered live `AudioBlock`s; its explicit interruption operation clears internal evidence and requires a fresh coordinator-issued epoch. The caller must also deliver revisioned clears to UI consumers. No capture backend, library snapshot, or desktop presentation is connected by this experiment. Generated synthetic tests do not establish real-music accuracy, latency, platform support, or legal clearance for distributing Essentia.


The [Essentia dependency spike](docs/essentia-spike.md) records research builds, licensing considerations and the proposed tonal architecture; the combined CLI remains experimental.


The experimental worker-only aubio beat tracker is not connected to the CLI or snapshots; see [progress](docs/progress.md) for its timing and qualification limits.

## Provisional library storage increment

`BEATGLASS_BUILD_LIBRARY_PROTOTYPE=ON` enables private, not yet product-wired SQLite and job-executor primitives. SQLite is declared in the pinned vcpkg manifest for reproducible development toolchains. On WSL Ubuntu 22.04, install `libsqlite3-dev`, then configure and test as follows (the Catch2 override is optional when network download is available):

```sh
cmake -S . -B /tmp/beatglass-library-phase1 -DBUILD_TESTING=ON -DBEATGLASS_BUILD_LIBRARY_PROTOTYPE=ON -DFETCHCONTENT_SOURCE_DIR_CATCH2=/tmp/beatglass-slice/_deps/catch2-src
cmake --build /tmp/beatglass-library-phase1 -j 3
ctest --test-dir /tmp/beatglass-library-phase1 --output-on-failure
```

If a platform does not provide SQLite3 development headers and a vcpkg toolchain is not available, the same prototype tests can use the pinned SQLite 3.45.3 amalgamation fetched by CMake:

```sh
cmake -S . -B /tmp/beatglass-library-fetch -DBUILD_TESTING=ON \
  -DBEATGLASS_BUILD_LIBRARY_PROTOTYPE=ON -DBEATGLASS_FETCH_SQLITE3=ON
cmake --build /tmp/beatglass-library-fetch
ctest --test-dir /tmp/beatglass-library-fetch --output-on-failure
```

The fallback is opt-in, verifies the upstream archive SHA-256, and is intended for development/test environments; production packaging should continue to use the platform package manager or the pinned vcpkg manifest.

This is an isolated review increment, not a functioning library backend. File hashing and file-version validation, actual DSP integration, typed public outcomes, individual job cancellation/progress, result schema, database location and pinning remain open. Do not use the prototype for user data. It does not write audio or tags.


The experimental CLI also accepts `--json`, alone or with `--replay`. Normal JSON output is one object; replay emits one JSON object per observed block followed by a final result object (JSON Lines). `schema_version` is 1, `observed_through` is an exclusive frame boundary, `duration_seconds` is derived from decoded frames and sample rate, and `bpm: null` means unknown. The beat count covers the current acquisition. These are preliminary tempo-only outputs: they do not contain key or chord estimates, and replay runs without real-time pacing. Errors are reported on stderr with a nonzero exit status; a replay error can leave a partial JSON Lines stream without a final result.

The optional `BEATGLASS_BUILD_LIBRARY_FINGERPRINT` setting (with `BEATGLASS_BUILD_LIBRARY_PROTOTYPE`) builds provisional bounded SHA-256 file evidence using OpenSSL. Its digest identifies the observed byte stream, not a separately opened decoder or a stable filesystem identity; it must not alone authorize cache reuse.

## OpenTelemetry & Spaniel Observability

Build with `-DBEATGLASS_ENABLE_TELEMETRY=ON` to enable OpenTelemetry traces, metrics, correlated logs, and named SQLite query tracing backed by [`zfogg/gotel`](https://github.com/zfogg/gotel). When disabled (the default), all telemetry calls in `include/beatglass/core/telemetry.hpp` compile to zero-overhead no-ops. Real-time audio callbacks never invoke telemetry APIs directly; consumer, worker, and UI threads observe lock-free counters and publish spans and metrics off the audio thread.

Run the local [`zfogg/spaniel`](https://github.com/zfogg/spaniel) collector with Docker Compose:

```sh
docker compose -p beatglass up -d
```

- **Spaniel UI / API / MCP**: `http://127.0.0.1:28081` (MCP endpoint `http://127.0.0.1:28081/mcp`, configured in `.agents/plugins/beatglass-mcp/mcp_config.json`)
- **OTLP gRPC**: `127.0.0.1:28084`
- **OTLP HTTP**: `127.0.0.1:28085`

Send telemetry from Beatglass binaries using `BEATGLASS_OTEL=1` (defaults to `http://127.0.0.1:28085`) or standard `OTEL_EXPORTER_OTLP_ENDPOINT` / `OTEL_SERVICE_NAME` / `OTEL_SDK_DISABLED` environment variables.

Declarative dashboards (`deploy/spaniel/dashboards/*.yaml`) and alerts (`deploy/spaniel/alerts/*.yaml`) are mounted into Spaniel and live-reloaded automatically:
- **Dashboards (5)**: `beatglass-live-dj`, `beatglass-library-analysis`, `beatglass-sqlite-storage`, `beatglass-ui-playback-viz`, `beatglass-cli-soak-quality`
- **Alerts (7)**: `beatglass-audio-dropouts`, `beatglass-capture-discontinuity-storm`, `beatglass-analysis-error-spike`, `beatglass-sqlite-slow-or-locked`, `beatglass-viz-frame-budget-breach`, `beatglass-deadlock-watchdog`, `beatglass-critical-log-errors`
