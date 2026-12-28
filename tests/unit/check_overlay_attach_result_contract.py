"""Verify startup handles native overlay attachment failures."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'if (overlayBridge && !overlayBridge.attach(djOverlay, window))'
if marker not in qml:
    raise SystemExit("Missing overlay attach result handling")
print("Overlay attach result contract verified (1 check)")
