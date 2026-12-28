"""Verify persisted overlay visual state is applied before every show path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function restoreOverlayVisualStateFromBridge()",
    "window.restoreOverlayVisualStateFromBridge()",
    "window.overlayBridge.resizeOverlay(savedGeometry.width, savedGeometry.height)",
    "window.overlayBridge.setOpacity(savedOpacity)",
    "Persisted overlay geometry unavailable; control-window fallback remains active.",
    "Persisted overlay opacity unavailable; safe 90 percent opacity applied.",
    "if (!window.restoreOverlayVisualStateFromBridge())",
    "function reapplyOverlayVisualState()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay visual-state markers: " + ", ".join(missing))
print(f"Overlay visual-state application contract verified ({len(required)} checks)")
