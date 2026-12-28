"""Verify waveform and FFT values include overlay recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "waveformView"; checkable: true; checked: visualizationCanvas.viewMode === "waveform"; Accessible.value: (checked ? "selected" : "not selected") + (window.overlayDisplayRecoveryPending ? "; overlay recovery pending" : "; overlay ready")',
    'objectName: "spectrumView"; checkable: true; checked: visualizationCanvas.viewMode === "spectrum"; Accessible.value: (checked ? "selected" : "not selected") + (window.overlayDisplayRecoveryPending ? "; overlay recovery pending" : "; overlay ready")',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing visualization mode button value markers: " + ", ".join(missing))
print(f"Visualization mode button values contract verified ({len(required)} checks)")
