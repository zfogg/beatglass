"""Verify audio capture settings expose endpoint count and recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'Accessible.value: (window.endpointSelectionBridge ? window.endpointSelectionBridge.endpoints.length : 0) + " output endpoints" + (window.overlayDisplayRecoveryPending ? "; overlay recovery pending" : "; overlay ready")'
if marker not in qml:
    raise SystemExit("Missing audio capture group value marker")
print("Audio capture group value contract verified (1 check)")
