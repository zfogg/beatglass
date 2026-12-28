"""Verify rejected display selection restores the native selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("const requestedIndex = currentIndex", "window.persistOverlayDisplaySelection(requestedIndex, currentText)", "currentIndex = window.overlayBridge && window.overlayBridge.screenIndex >= 0 ? window.overlayBridge.screenIndex : 0"):
    if marker not in qml:
        raise SystemExit(f"Missing display rollback marker: {marker}")
print("Overlay display selection rollback contract verified (3 checks)")
