"""Verify geometry description announces pending recovery when needed."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayGeometryStatus"',
    'Accessible.description: window.overlayBridge && window.overlayBridge.geometry',
    '"Persisted overlay position and size: " + text',
    'window.overlayDisplayRecoveryPending ? ". Recovery is pending." : "."',
    '"Persisted overlay position and size unavailable; control-window fallback remains active."',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing geometry description recovery markers: " + ", ".join(missing))
print(f"Overlay geometry description recovery contract verified ({len(required)} checks)")
