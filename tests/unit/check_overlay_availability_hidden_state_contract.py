"""Verify availability loss does not masquerade as user-hidden state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.hideOverlayAndRestoreControls()\n                    window.overlayHiddenByUser = false'
if marker not in qml:
    raise SystemExit("Missing availability hidden-state correction")
print("Overlay availability hidden-state contract verified (1 check)")
