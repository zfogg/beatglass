"""Verify persisted restore status exposes native position and dimensions."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayRestoreState"',
    'window.overlayBridge.geometry.x + "," + window.overlayBridge.geometry.y',
    'window.overlayBridge.geometry.width + "×" + window.overlayBridge.geometry.height',
    '"geometry unavailable"',
    'window.overlayBridge.displayName',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing restore position markers: " + ", ".join(missing))
print(f"Overlay restore position details contract verified ({len(required)} checks)")
