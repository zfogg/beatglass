"""Verify persisted restore accessibility text describes all settings."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayRestoreState"',
    'Accessible.description: "Restored overlay display, size, and opacity',
    'including whether recovery is pending',
    'ToolTip.text: "Persisted display, size, opacity, and recovery state',
    'Accessible.role: Accessible.Status',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing restore accessibility detail markers: " + ", ".join(missing))
print(f"Overlay restore accessibility details contract verified ({len(required)} checks)")
