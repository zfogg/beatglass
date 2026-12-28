"""Verify geometry status exposes pending recovery in its accessible value."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayGeometryStatus"',
    'Accessible.value: text + (window.overlayDisplayRecoveryPending ? "; recovery pending" : "")',
    'Accessible.role: Accessible.Status',
    'Persisted overlay position and size unavailable; control-window fallback remains active.',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing geometry recovery value markers: " + ", ".join(missing))
print(f"Overlay geometry recovery value contract verified ({len(required)} checks)")
