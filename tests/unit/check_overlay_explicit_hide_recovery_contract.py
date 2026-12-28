"""Verify an explicit user hide cancels automatic availability re-show."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function hideOverlayAndRestoreControls()",
    "window.overlayWasVisibleBeforeAvailabilityLoss = false",
    "window.overlayBridge.hideOverlay()",
    "function onAvailableChanged()",
    "if (window.overlayWasVisibleBeforeAvailabilityLoss)",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing explicit hide recovery markers: " + ", ".join(missing))
if qml.index("window.overlayWasVisibleBeforeAvailabilityLoss = false") > qml.index("window.overlayBridge.hideOverlay()"):
    raise SystemExit("explicit hide must clear recovery visibility before hiding native overlay")
print(f"Overlay explicit-hide recovery contract verified ({len(required)} checks)")
