"""Verify and package a qualified native PipeWire run for transfer."""
import hashlib
import json
import os
import sys
import subprocess
from datetime import datetime, timezone
import zipfile
from pathlib import Path


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


if len(sys.argv) != 3:
    raise SystemExit("usage: package_native_evidence.py SUMMARY.json OUTPUT.zip")
summary_path = Path(sys.argv[1]).resolve()
output_path = Path(sys.argv[2]).resolve()
summary = json.loads(summary_path.read_text(encoding="utf-8"))
if not summary.get("qualified"):
    raise SystemExit("native qualification summary is not qualified")
if summary.get("failed_command") is not None:
    raise SystemExit("native qualification has a failed command")

artifacts = [summary_path]
transition_schema = None
transition_commit = None
required_keys = {"native_discovery_json", "native_junit"}
for key, digest_key in (("native_discovery_json", "native_discovery_sha256"),
                        ("native_junit", "native_junit_sha256"),
                        ("native_transition_json", "native_transition_sha256"),
                        ("capture_plan", "capture_plan_sha256")):
    if key not in summary or summary[key] is None:
        if key in required_keys:
            raise SystemExit(f"missing required evidence key: {key}")
        continue
    if not isinstance(summary[key], str) or not summary[key].strip():
        raise SystemExit(f"invalid evidence path for {key}")
    path = Path(summary[key]).resolve()
    if path.is_symlink() or not path.is_file():
        raise SystemExit(f"missing evidence artifact: {path}")
    if summary.get(digest_key) != digest(path):
        raise SystemExit(f"{key} digest mismatch")
    if key == "native_transition_json":
        transition_count = summary.get("native_transition_event_count")
        if not isinstance(transition_count, int) or isinstance(transition_count, bool) or transition_count <= 0:
            raise SystemExit("native summary has no positive transition event count")
        transition_payload = json.loads(path.read_text(encoding="utf-8"))
        transition_schema = transition_payload.get("schema")
        transition_commit = transition_payload.get("commit")
        transition_events = transition_payload.get("events", transition_payload)
        if not isinstance(transition_events, list) or len(transition_events) != transition_count:
            raise SystemExit("transition event count does not match native summary")
        if not str(transition_payload.get("platform", "")).lower().startswith("linux"):
            raise SystemExit("transition evidence is not from a Linux host")
        if transition_payload.get("commit") != summary.get("commit"):
            raise SystemExit("transition evidence commit does not match summary")
        validator = Path(__file__).with_name("validate_pipewire_transition_evidence.py")
        check = subprocess.run([sys.executable, str(validator), str(path)], capture_output=True, text=True, check=False)
        if check.returncode:
            raise SystemExit(check.stderr or check.stdout or "transition evidence validation failed")
    artifacts.append(path)
for command in summary.get("commands", []):
    for key in ("stdout", "stderr"):
        value = command.get(key)
        if value:
            path = Path(value).resolve()
            if path.is_file() and not path.is_symlink() and path not in artifacts:
                artifacts.append(path)
if len({path.name for path in artifacts}) != len(artifacts):
    raise SystemExit("evidence artifacts have colliding archive names")
if len({path.name.casefold() for path in artifacts}) != len(artifacts):
    raise SystemExit("evidence artifacts have case-insensitive archive name collisions")
if any(any(ord(char) < 32 for char in path.name) for path in artifacts):
    raise SystemExit("evidence artifacts have control characters in archive names")

if output_path.exists() or output_path.is_symlink():
    raise SystemExit(f"refusing to overwrite existing output: {output_path}")
output_path.parent.mkdir(parents=True, exist_ok=True)
epoch = max(0, int(os.environ.get("SOURCE_DATE_EPOCH", "0")))
archive_time = datetime.fromtimestamp(epoch, timezone.utc).replace(tzinfo=None)
archive_time = max(archive_time, datetime(1980, 1, 1))
try:
    with zipfile.ZipFile(output_path, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(artifacts, key=lambda item: item.name):
            info = zipfile.ZipInfo(path.name, archive_time.timetuple()[:6])
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, path.read_bytes())
        manifest = {
            "format": "beatglass-native-pipewire-evidence-v1",
            "commit": summary.get("commit"),
            "platform": summary.get("platform"),
            "qualified": True,
            "source_date_epoch": epoch,
            "archive_timestamp_utc": archive_time.isoformat() + "Z",
            "transition_event_count": summary.get("native_transition_event_count"),
            "transition_schema": transition_schema,
            "transition_commit": transition_commit,
            "capture_plan": summary.get("capture_plan"),
            "capture_plan_sha256": summary.get("capture_plan_sha256"),
            "capture_plan_validated": summary.get("capture_plan_validated", False),
            "artifacts": [
                {"name": path.name, "size": path.stat().st_size, "sha256": digest(path)}
                for path in artifacts
            ],
        }
        info = zipfile.ZipInfo("evidence-manifest.json", archive_time.timetuple()[:6])
        info.compress_type = zipfile.ZIP_DEFLATED
        archive.writestr(info, json.dumps(manifest, indent=2, sort_keys=True) + "\n")
except FileExistsError:
    raise SystemExit(f"refusing to overwrite existing output: {output_path}")
print(f"Packaged {len(artifacts)} native evidence files: {output_path}")
