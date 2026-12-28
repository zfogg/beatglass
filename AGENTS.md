# Repository instructions

Follow GitHub issue #1 as the product specification and execution plan. Start with the foundation and its exit gate before delegating parallel feature work. Keep README, decisions, progress and platform support status accurate.

## Ownership and coordination

Keep application implementation and application-private headers under `src/`, reusable implementations under `lib/`, library headers under `include/beatglass/`, and all test code and fixtures under `tests/`. Keep build artifacts outside source directories. Use isolated branches or worktrees for parallel work, with explicit module ownership. Coordinate shared headers, schemas, central build configuration, dependencies and CI through the integration owner; propose contract changes before depending on them. Preserve user audio files and do not write tags without explicit user action.

## Audio and concurrency

The capture callback may only copy into preallocated bounded storage and record timing/status: no allocations, blocking locks, DSP, database, UI calls or ordinary logging. Define ownership, sample-position timing, epochs, overflow and discontinuities explicitly. Keep GUI, audio and database work on appropriate threads. Shut down and cancel safely, and reacquire after discontinuities. Product paths must use real analysis and actual output capture, not placeholders.

## Testing and qualification

Every implementing agent writes and runs meaningful unit tests alongside its work, runs relevant existing tests, and reports exact commands and results. Every bug fix requires a regression test or an appropriate integration/native scenario. Use CTest and pinned Catch2 v3 for shared C++ tests; keep CI passing on Linux, macOS and Windows. Record unrun checks honestly. Native qualification on actual Linux, Windows and macOS machines, including real desktop UI, audio and overlay scenarios, is required by issue #1; headless or CI results do not replace it. Record build identity, environment, evidence and limitations. Do not claim completion until all issue gates have been met.

## Desktop UI and visual debugging

When developing or debugging `beatglass-desktop` QML styling, layouts, themes, icons, overlay rendering, or startup/transition behavior in **Debug builds** (these flags are compiled out and rejected in `Release`/`RelWithDebInfo`/`MinSizeRel` builds where `NDEBUG` is defined), capture rendered windows directly with the built-in screenshot CLI flags and visually inspect the resulting `.png` files:

- `--screenshot [<path>] [<MM:SS.F>]` (**Debug builds only**) captures the rendered main window only (`.png` only; defaults to a timestamped file in a writable shell working directory or the OS `Pictures/Screenshots` fallback).
- `--screenshot-overlay [<path>] [<MM:SS.F>]` (**Debug builds only**) auto-shows and captures the standalone `djOverlay` window only when requested (`.png` only).
- Repeat flags in one invocation for multi-shot timing or flicker debugging (for example `--screenshot /tmp/main-0s.png 00:00.00 --screenshot /tmp/main-1s.png 00:01.00`, or combine `--screenshot` and `--screenshot-overlay` at the same timestamp into distinct files). Duplicate normalized output paths (within or across flags) and duplicate timestamps targeting the same window fail fast before rendering.
- Keep temporary debug screenshots outside the repository tree (such as `/tmp` or scratch directories) so the working tree stays clean.

## API documentation

Document every new or changed C++ header and its relevant declarations with Hawkmoth-compatible comments. Describe actual ownership, threading, timing, error behavior and provisional status where applicable; update the API reference and run the warnings-as-errors documentation build described in README.md. Coordinate shared-header comments and contracts with the integration owner.

## OpenTelemetry and Spaniel observability

Instrument new features, refactors, and bug fixes with OpenTelemetry through `include/beatglass/core/telemetry.hpp` (backed by `zfogg/gotel` when built with `-DBEATGLASS_ENABLE_TELEMETRY=ON`).

- **Instrumentation discipline**: Add or update operation spans (`OperationId`), bounded metrics (`MetricId`), structured attributes, correlated logs (`telemetry::log`), and SQLite named queries (`lib/library/sqlite_cache.cpp`) as code evolves. Never call telemetry APIs inside real-time audio capture callbacks (`pw_stream`, CoreAudio IOProc, WASAPI loopback); observe lock-free ring-buffer counters and discontinuities from consumer/worker/UI threads instead. Redact user file paths and credentials from command-line resource attributes.
- **Unit & wire tests**: Every telemetry addition or refactor must include unit tests covering both enabled and disabled/no-op behavior and, when touching OTLP emission or SQLite tracing, an end-to-end wire test verifying emitted spans, metrics, and logs.
- **Use Spaniel while building and debugging**: Run the local collector with `docker compose -p beatglass up -d` (UI/API/MCP at `http://127.0.0.1:28081`, OTLP gRPC `127.0.0.1:28084`, OTLP HTTP `127.0.0.1:28085`) and send telemetry with `BEATGLASS_OTEL=1` or `OTEL_EXPORTER_OTLP_ENDPOINT=http://127.0.0.1:28085`. Use the project Spaniel MCP server (`.agents/plugins/beatglass-mcp/mcp_config.json`) or Spaniel HTTP API during development to inspect traces (`list_traces`, `get_trace`), check semantic-convention hygiene (`list_lint_warnings`), compare before/after runs (`diff_sessions`), and preview panels and alerts (`run_dashboard_panel`, `preview_alert`).
- **Keep dashboards and alerts evolving**: Declarative definitions live in `deploy/spaniel/dashboards/*.yaml` and `deploy/spaniel/alerts/*.yaml` and are live-reloaded by Spaniel. Keep them accurate as operations, metrics, attributes, or queries change, and freely add, refine, or reorganize dashboards and alerts whenever better visibility helps build or operate Beatglass. Always validate modified YAML definitions against the running Spaniel server before finishing.
