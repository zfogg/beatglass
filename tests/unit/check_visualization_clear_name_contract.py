"""Verify clear-selection action names overlay recovery context."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "visualizationClearSelection"',
    'Accessible.name: "Clear visualization selection, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")',
    'Accessible.value: enabled ? "available" : "unavailable"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing clear selection markers: " + ", ".join(missing))
print(f"Visualization clear name contract verified ({len(required)} checks)")
