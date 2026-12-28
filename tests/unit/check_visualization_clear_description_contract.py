"""Verify clear-selection description includes overlay recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "visualizationClearSelection"',
    '"Clear the selected waveform or FFT position; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")',
    '"There is no selected waveform or FFT position to clear; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing clear description markers: " + ", ".join(missing))
print(f"Visualization clear description contract verified ({len(required)} checks)")
