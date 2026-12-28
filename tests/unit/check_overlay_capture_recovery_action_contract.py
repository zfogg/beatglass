"""Verify the overlay capture recovery action exposes actionable state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayCaptureRecoveryAction"',
    'Accessible.value: enabled ? "retry available; capture status error" : "retry unavailable"',
    '"Retry the selected output capture for the overlay and wait for a fresh accepted snapshot; settings revision "',
    '"Overlay capture retry is unavailable; settings revision "',
    'ToolTip.text: Accessible.description',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay capture recovery markers: " + ", ".join(missing))
print(f"Overlay capture recovery action contract verified ({len(required)} checks)")
