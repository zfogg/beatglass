"""Verify persisted overlay geometry and opacity failures abort reapply."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("if (!window.overlayBridge.resizeOverlay(savedGeometry.width, savedGeometry.height))", "if (!window.overlayBridge.setOpacity(savedOpacity))", "return false"):
    if marker not in qml:
        raise SystemExit(f"Missing reapply result marker: {marker}")
print("Overlay reapply result contract verified (3 checks)")
