"""Verify successful settings synchronization clears recovery-pending state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'if (visualStateReady) {\n            window.overlayDisplayRecoveryPending = false'
if marker not in qml:
    raise SystemExit("Missing successful sync recovery clear")
print("Overlay sync recovery clear contract verified (1 check)")
