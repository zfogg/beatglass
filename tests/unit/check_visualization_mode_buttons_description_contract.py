"""Verify waveform and FFT descriptions include overlay recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "waveformView"',
    '"Waveform view is selected; show the selectable time-domain waveform." : "Show the selectable time-domain waveform.") + (window.overlayDisplayRecoveryPending',
    'objectName: "spectrumView"',
    '"FFT view is selected; show the selectable frequency-domain FFT." : "Show the selectable frequency-domain FFT.") + (window.overlayDisplayRecoveryPending',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing mode button description markers: " + ", ".join(missing))
print(f"Visualization mode button descriptions contract verified ({len(required)} checks)")
