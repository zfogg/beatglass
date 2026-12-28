"""Verify persisted overlay dimensions reject non-finite values."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
if qml.count("!isFinite(geometry.width)") < 1 or qml.count("!isFinite(window.overlayBridge.geometry.width)") < 1:
    raise SystemExit("Missing finite overlay dimension validation")
print("Overlay geometry finite dimensions contract verified (2 checks)")
