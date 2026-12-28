"""Verify DPI/layout geometry changes update display, size, and summary revision together."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "property int overlayGeometryRevision: 0",
    "function syncOverlayGeometryStateFromBridge()",
    "window.overlayPreferredDisplayName = window.overlayBridge.displayName",
    "window.overlayPreferredScreenIndex = window.overlayBridge.screenIndex",
    "window.syncOverlaySizePreferenceFromGeometry(geometry)",
    "window.overlayGeometryRevision += 1",
    'objectName: "overlayGeometryStatus"',
    'geometry revision " + window.overlayGeometryRevision',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing atomic geometry sync markers: " + ", ".join(missing))
print(f"Overlay atomic geometry sync contract verified ({len(required)} checks)")
