"""Verify geometry tooltip reflects pending recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayGeometryStatus"',
    'ToolTip.text: window.overlayDisplayRecoveryPending',
    '"Current persisted overlay position and size; recovery is pending"',
    '"Current persisted overlay position and size"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing geometry tooltip markers: " + ", ".join(missing))
print(f"Overlay geometry tooltip contract verified ({len(required)} checks)")
