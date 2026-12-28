"""Verify overlay geometry synchronization rejects incomplete rectangles."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = "window.overlayBridge.geometry.width <= 0\n                || window.overlayBridge.geometry.height <= 0"
if marker not in qml:
    raise SystemExit("Missing overlay geometry width/height validation")
print("Overlay geometry validation contract verified (1 check)")
