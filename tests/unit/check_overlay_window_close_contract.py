"""Verify native overlay state is finalized when the control window closes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "onClosing: function(close) {",
    "window.overlayWasVisibleBeforeAvailabilityLoss = false",
    "window.overlayDisplayRecoveryPending = false",
    "if (overlayBridge) overlayBridge.hideOverlay()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay window-close markers: " + ", ".join(missing))
close = qml.index("onClosing: function(close) {")
if not (close < qml.index("window.overlayDisplayRecoveryPending = false", close) < qml.index("overlayBridge.hideOverlay()", close)):
    raise SystemExit("window close must clear transient state before native hide")
print(f"Overlay window-close contract verified ({len(required)} checks)")
