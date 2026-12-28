"""Executable contract for sample-rate-aware playback seek."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
for marker in ("currentFrame - 5 * playbackSampleRate.value", "currentFrame + 5 * playbackSampleRate.value", "selected sample rate"):
    assert marker in qml, marker
print("Issue #76 sample-rate-aware seek contract verified")
