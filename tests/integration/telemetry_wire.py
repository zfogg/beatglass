#!/usr/bin/env python3
"""End-to-end OTLP wire verification for Beatglass telemetry (traces, metrics, logs, SQLite)."""

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import subprocess
import sys
import threading


def run_test(probe_path: str) -> int:
    received: list[tuple[str, bytes]] = []
    lock = threading.Lock()

    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def do_POST(self) -> None:
            length = int(self.headers.get("Content-Length", "0"))
            body = self.rfile.read(length)
            with lock:
                received.append((self.path, body))
            self.send_response(200)
            self.send_header("Content-Type", "application/x-protobuf")
            self.send_header("Content-Length", "0")
            self.send_header("Connection", "close")
            self.end_headers()

        def log_message(self, format: str, *args: object) -> None:
            return

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    port = server.server_address[1]
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()

    try:
        env = os.environ.copy()
        env["OTEL_EXPORTER_OTLP_ENDPOINT"] = f"http://127.0.0.1:{port}"
        env["OTEL_SERVICE_NAME"] = "beatglass-wire-test"
        secret_arg = "/home/secret-user/private-track.wav"
        proc = subprocess.run(
            [probe_path, "--database", "/tmp/secret-db-path.sqlite", secret_arg],
            env=env,
            capture_output=True,
            text=True,
            timeout=30,
        )
        if proc.returncode != 0:
            print(f"probe failed ({proc.returncode}): {proc.stderr}", file=sys.stderr)
            return 1
    finally:
        server.shutdown()
        server.server_close()

    paths = {p for p, _ in received}
    for required in ("/v1/traces", "/v1/metrics", "/v1/logs"):
        assert required in paths, f"missing signal {required}; received {paths}"

    traces_blob = b"".join(b for p, b in received if p == "/v1/traces")
    metrics_blob = b"".join(b for p, b in received if p == "/v1/metrics")
    logs_blob = b"".join(b for p, b in received if p == "/v1/logs")
    all_blob = traces_blob + metrics_blob + logs_blob

    # Verify CLI arguments and SQLite bind values were redacted.
    assert b"secret-user" not in all_blob, "user audio path leaked into telemetry!"
    assert b"secret-db-path" not in all_blob, "database path leaked into telemetry!"

    # Verify Beatglass spans and SQLite named queries arrived.
    for span_marker in (
        b"beatglass-wire-test",
        b"beatglass.cli.run",
        b"beatglass.library.storage_open",
        b"beatglass.library.publish",
        b"beatglass.library.analysis",
        b"beatglass.viz.render",
        b"beatglass.dsp.waveform_extract",
        b"beatglass.tracking.reacquire",
        b"beatglass.db.cache_find",
        b"beatglass.db.run_begin",
        b"beatglass.db.publish_complete_run",
        b"beatglass.db.collection_put",
        b"beatglass.audio.format",
        b"beatglass.tempo.bpm",
        b"beatglass.cache.hit",
    ):
        assert span_marker in traces_blob, f"missing trace marker {span_marker!r}"

    # Verify Beatglass metrics arrived.
    for metric_marker in (
        b"beatglass.library.cache.hits",
        b"beatglass.library.cache.misses",
        b"beatglass.dsp.realtime_factor",
        b"beatglass.viz.frame_duration_ms",
        b"beatglass.capture.queue_depth",
        b"beatglass.tracking.acquisition_ms",
        b"beatglass.process.rss_bytes",
        b"db.client.operation.duration",
    ):
        assert metric_marker in metrics_blob, f"missing metric marker {metric_marker!r}"

    # Verify correlated log arrived.
    assert b"beatglass telemetry probe started" in logs_blob, "missing correlated log record"

    print(
        f"beatglass telemetry wire test passed "
        f"(traces={len(traces_blob)}B, metrics={len(metrics_blob)}B, logs={len(logs_blob)}B)"
    )
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <telemetry_probe_binary>", file=sys.stderr)
        sys.exit(2)
    sys.exit(run_test(sys.argv[1]))
