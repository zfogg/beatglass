"""Executable contract for the time-aligned visualization playhead slider."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "visualizationPositionSlider"')
block = qml[start:start + 1200]
for marker in ("visualizationCanvas.selectedPosition", "onMoved", "Choose the waveform playhead position"):
    assert marker in block, marker
print("Issue #76 visualization playhead slider contract verified")
