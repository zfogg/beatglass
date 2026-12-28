"""Verify geometry/DPI changes can complete pending monitor recovery."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function onGeometryChanged()",
    "window.overlayDisplayRecoveryPending",
    "window.overlayBridge.screenNames.length > 0",
    "!window.overlayDisplaySelectionRequired",
    "window.recoverOverlayAfterDisplayChange()",
    "retryOverlay.forceActiveFocus()",
    "window.syncOverlayGeometryStateFromBridge()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing geometry monitor recovery markers: " + ", ".join(missing))
print(f"Overlay geometry monitor recovery contract verified ({len(required)} checks)")
