"""Verify invalid native settings enter overlay recovery-pending state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayDisplayRecoveryPending = true\n            return false'
if marker not in qml:
    raise SystemExit("Missing settings recovery-pending state")
print("Overlay settings recovery state contract verified (1 check)")
