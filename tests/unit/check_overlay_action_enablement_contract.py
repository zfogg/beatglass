"""Verify unavailable overlay actions identify fallback instead of claiming success."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "showOverlay"',
    'objectName: "restoreOverlay"',
    'objectName: "reapplyOverlaySettings"',
    'Accessible.value: enabled ? "available" :',
    'Native overlay unavailable; control-window fallback remains available',
    'Overlay unavailable; control-window fallback is active',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay action enablement markers: " + ", ".join(missing))
print(f"Overlay action enablement contract verified ({len(required)} checks)")
