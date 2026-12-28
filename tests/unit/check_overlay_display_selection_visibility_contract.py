"""Verify display selection clears stale availability-loss visibility intent."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayLaunchFallbackActive = false\n        window.overlayWasVisibleBeforeAvailabilityLoss = false\n        window.overlayDisplaySelectionRequired = false'
if marker not in qml:
    raise SystemExit("Missing display-selection visibility reset")
print("Overlay display-selection visibility contract verified (1 check)")
