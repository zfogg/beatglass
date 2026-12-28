"""Verify stale/no-display selection activates overlay fallback state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayDisplayRecoveryPending = window.overlayBridge.screenNames.length === 0 || window.overlayDisplaySelectionRequired\n        window.overlayLaunchFallbackActive = window.overlayDisplaySelectionRequired'
if marker not in qml:
    raise SystemExit("Missing display fallback state synchronization")
print("Overlay display fallback state contract verified (1 check)")
