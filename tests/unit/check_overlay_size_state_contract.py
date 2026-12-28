"""Verify overlay geometry keeps the size setting synchronized after restore."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function syncOverlaySizePreferenceFromGeometry(geometry)",
    "const sizes = [[250, 110], [310, 130], [430, 180]]",
    "window.overlayPreferredSizeIndex = best",
    "window.syncOverlaySizePreferenceFromGeometry(savedGeometry)",
    "window.syncOverlaySizePreferenceFromGeometry(window.overlayBridge.geometry)",
    'objectName: "overlaySize"',
    "currentIndex: window.overlayPreferredSizeIndex",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay size state markers: " + ", ".join(missing))
if qml.count("function syncOverlaySizePreferenceFromGeometry(geometry)") != 1:
    raise SystemExit("overlay size synchronization must have one canonical helper")
print(f"Overlay size state contract verified ({len(required)} checks)")
