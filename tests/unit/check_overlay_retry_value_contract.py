"""Verify overlay retry action exposes recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'Accessible.value: window.overlayDisplayRecoveryPending ? "available; overlay recovery pending" : "available; overlay ready"'
if marker not in qml:
    raise SystemExit("Missing overlay retry value marker")
print("Overlay retry value contract verified (1 check)")
