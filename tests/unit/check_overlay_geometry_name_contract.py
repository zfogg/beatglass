"""Verify geometry status name communicates pending recovery."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayGeometryStatus"',
    'Accessible.name: "Overlay geometry status: " + text',
    'window.overlayDisplayRecoveryPending ? " (recovery pending)"',
    'Accessible.value: text + (window.overlayDisplayRecoveryPending ? "; recovery pending" : "")',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing geometry accessible-name markers: " + ", ".join(missing))
print(f"Overlay geometry accessible-name contract verified ({len(required)} checks)")
