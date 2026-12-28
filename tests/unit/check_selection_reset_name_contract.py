"""Verify selection reset status names overlay recovery context."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "visualizationSelectionResetFeedback"',
    'Accessible.name: "Visualization selection reset status, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")',
    'Accessible.value: text',
    'ToolTip.text: "Why the visualization selection was cleared"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing selection reset markers: " + ", ".join(missing))
print(f"Selection reset name contract verified ({len(required)} checks)")
