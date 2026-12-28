"""Verify monitor recovery state is exposed through the display status control."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayDisplayStatus"',
    'window.overlayDisplayRecoveryPending ? "; recovery pending"',
    'The saved display is being recovered',
    'Accessible.name: "Current overlay display: " + text',
    'Accessible.role: Accessible.StaticText',
    'objectName: "overlayDisplayEmptyState"',
    'objectName: "overlayMissingDisplayRecovery"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay screen accessibility markers: " + ", ".join(missing))
print(f"Overlay screen accessibility contract verified ({len(required)} checks)")
