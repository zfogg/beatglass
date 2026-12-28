"""Executable contract for configurable playback seek steps."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
for marker in ('objectName: "seekSeconds"', "seekSeconds.value * playbackSampleRate.value", "Choose the playback seek step"):
    assert marker in qml, marker
print("Issue #76 configurable seek step contract verified")
