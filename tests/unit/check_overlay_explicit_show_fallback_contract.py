"""Verify explicit show clears stale recovery intent and restores fallback on failure."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function showOverlayAndHideControls()",
    "window.overlayDisplayRecoveryPending = true",
    "window.overlayWasVisibleBeforeAvailabilityLoss = false",
    "window.overlayDisplayRecoveryPending = false",
    "if (!window.overlayBridge.showOverlay())",
    "window.show()",
    "window.requestActivate()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing explicit show fallback markers: " + ", ".join(missing))
print(f"Overlay explicit-show fallback contract verified ({len(required)} checks)")
