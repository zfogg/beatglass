"""Verify hide action derives hidden state and announcement from native result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("const hidden = !window.overlayBridge || window.overlayBridge.hideOverlay()", "window.overlayHiddenByUser = hidden", "window.announceCaptureRecoveryState(hidden"):
    if marker not in qml:
        raise SystemExit(f"Missing hide state marker: {marker}")
print("Overlay hide state contract verified (3 checks)")
