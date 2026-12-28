"""Verify no enumerated displays require display selection recovery."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayDisplaySelectionRequired = window.overlayBridge.screenNames.length === 0 || savedIndex < 0'
if marker not in qml:
    raise SystemExit("Missing no-display selection requirement")
print("Overlay no-display selection contract verified (1 check)")
