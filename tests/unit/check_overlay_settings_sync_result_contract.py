"""Verify settings synchronization fails closed when visual restore fails."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.announceCaptureRecoveryState("Overlay settings could not be synchronized; control-window fallback remains active.")'
if marker not in qml or 'return visualStateReady || (geometry && geometry.width > 0)' in qml:
    raise SystemExit("Missing fail-closed overlay settings synchronization")
print("Overlay settings sync result contract verified (1 check)")
