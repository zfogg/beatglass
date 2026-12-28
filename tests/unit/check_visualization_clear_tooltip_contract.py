"""Verify clear-selection tooltip includes overlay recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'ToolTip.text: (enabled ? "Clear the selected visualization position" : "No visualization position is selected") + "; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")'
if marker not in qml:
    raise SystemExit("Missing clear-selection tooltip marker")
print("Visualization clear tooltip contract verified (1 check)")
