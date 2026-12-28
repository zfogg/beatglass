"""Capture immutable PipeWire inventory plus qualification tool identity."""
import json
import hashlib
import os
import platform
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from manifest_contract import audio_sink_count, inventory_digest, validate_inventory_shape

if platform.system() != "Linux":
    print("PipeWire manifest capture pending: run on Linux")
    raise SystemExit(0)
if len(sys.argv) != 2:
    raise SystemExit("usage: capture_pipewire_manifest.py OUTPUT")
output = Path(sys.argv[1])
if output.exists() or output.is_symlink():
    raise SystemExit("refusing to overwrite existing manifest")
dump = subprocess.run(["pw-dump"], check=False, capture_output=True, text=True)
if dump.returncode:
    raise SystemExit(f"pw-dump failed: {dump.stderr.strip()}")
try:
    inventory = json.loads(dump.stdout)
except json.JSONDecodeError as exc:
    raise SystemExit(f"pw-dump returned invalid JSON: {exc}")
if not isinstance(inventory, list):
    raise SystemExit("pw-dump returned a non-list inventory")
# Retain PipeWire objects that carry info.props (metadata/profiler entries omit
# info.props in live pw-dump output) while failing closed on malformed entries,
# and normalize integer object.serial values to strings for the manifest schema.
normalized = []
for item in inventory:
    if not isinstance(item, dict):
        raise SystemExit("pw-dump returned a non-object inventory entry")
    info = item.get("info")
    if info is None:
        continue
    if not isinstance(info, dict):
        raise SystemExit("pw-dump returned an invalid info field")
    props = info.get("props")
    if props is None:
        continue
    if not isinstance(props, dict):
        raise SystemExit("pw-dump returned an invalid info.props field")
    entry = dict(item)
    info_copy = dict(info)
    props_copy = dict(props)
    if isinstance(props_copy.get("object.serial"), int) and not isinstance(props_copy["object.serial"], bool):
        props_copy["object.serial"] = str(props_copy["object.serial"])
    info_copy["props"] = props_copy
    entry["info"] = info_copy
    normalized.append(entry)
inventory = normalized
shape_error = validate_inventory_shape(inventory)
if shape_error:
    raise SystemExit(f"pw-dump returned invalid inventory: {shape_error}")
if not any(isinstance(item, dict) and item.get("info", {}).get("props", {}).get("media.class") == "Audio/Sink" for item in inventory):
    raise SystemExit("pw-dump returned no Audio/Sink")
version = subprocess.run(["pw-cli", "--version"], check=False,
                         capture_output=True, text=True).stdout.strip()
manifest = {"schema_version": 1,
            "captured_at_utc": datetime.now(timezone.utc).isoformat(),
            "host_platform": platform.platform(),
            "python_version": platform.python_version(),
            "pipewire_cli_version": version,
            "audio_sink_count": audio_sink_count(inventory),
            "inventory": inventory}
manifest["inventory_sha256"] = inventory_digest(inventory)
output.parent.mkdir(parents=True, exist_ok=True)
with tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=output.parent,
                                 prefix=f".{output.name}.", suffix=".tmp", delete=False) as temporary:
    temporary.write(json.dumps(manifest, indent=2) + "\n")
    temporary_name = temporary.name
try:
    os.link(temporary_name, output)
except FileExistsError:
    raise SystemExit("refusing to overwrite existing manifest")
finally:
    Path(temporary_name).unlink(missing_ok=True)
print(f"wrote PipeWire qualification manifest: {output}")
