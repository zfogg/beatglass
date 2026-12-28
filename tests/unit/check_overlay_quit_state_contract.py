"""Verify quitting cancels recovery intent before hiding the native overlay."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function quitApplication()",
    "window.overlayWasVisibleBeforeAvailabilityLoss = false",
    "window.overlayDisplayRecoveryPending = false",
    "window.overlayBridge.hideOverlay()",
    "Beatglass is quitting; overlay hidden and persisted settings retained.",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay quit-state markers: " + ", ".join(missing))
if qml.index("window.overlayDisplayRecoveryPending = false", qml.index("function quitApplication()")) > qml.index("window.overlayBridge.hideOverlay()", qml.index("function quitApplication()")):
    raise SystemExit("quit must clear recovery state before hiding native overlay")
print(f"Overlay quit-state contract verified ({len(required)} checks)")
