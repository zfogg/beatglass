"""Verify failed overlay show activates fallback state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'if (!window.overlayBridge.showOverlay()) {\n            window.overlayLaunchFallbackActive = true'
if marker not in qml:
    raise SystemExit("Missing show-failure fallback state")
print("Overlay show fallback state contract verified (1 check)")
