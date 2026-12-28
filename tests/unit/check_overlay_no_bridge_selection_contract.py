"""Verify missing overlay bridge requires display selection recovery."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayDisplayRecoveryPending = true\n            window.overlayDisplaySelectionRequired = true'
if marker not in qml:
    raise SystemExit("Missing no-bridge display selection state")
print("Overlay no-bridge selection contract verified (1 check)")
