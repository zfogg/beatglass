"""Verify overlay action group communicates availability and recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayActions"',
    'window.overlayDisplayRecoveryPending ?', 
    '"unavailable; control-window fallback active"',
    'recovery is pending and the control-window fallback remains available.',
    '"Overlay actions are available; recovery is pending"',
    '"Overlay window actions are unavailable; control-window fallback is active"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay action state markers: " + ", ".join(missing))
print(f"Overlay actions state contract verified ({len(required)} checks)")
