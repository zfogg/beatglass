"""Verify availability recovery only restores overlay visibility when needed."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "property bool overlayWasVisibleBeforeAvailabilityLoss: false",
    "window.overlayWasVisibleBeforeAvailabilityLoss = djOverlay.visible",
    "window.hideOverlayAndRestoreControls()",
    "if (window.overlayWasVisibleBeforeAvailabilityLoss)",
    "window.recoverOverlayAfterDisplayChange()",
    "window.overlayWasVisibleBeforeAvailabilityLoss = false",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay visibility recovery markers: " + ", ".join(missing))
print(f"Overlay visibility recovery contract verified ({len(required)} checks)")
