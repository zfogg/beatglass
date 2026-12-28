"""Verify startup synchronizes display, geometry, size, and opacity from native state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function syncOverlaySettingsFromBridge()",
    "window.syncOverlaySettingsFromBridge()",
    "window.restoreOverlayDisplaySelectionFromBridge()",
    "const visualStateReady = window.restoreOverlayVisualStateFromBridge()",
    "Overlay settings synchronized from native state.",
    "window.syncOverlaySizePreferenceFromGeometry(savedGeometry)",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing native overlay sync markers: " + ", ".join(missing))
if qml.count("function syncOverlaySettingsFromBridge()") != 1:
    raise SystemExit("native overlay synchronization must have one canonical helper")
print(f"Overlay native synchronization contract verified ({len(required)} checks)")
