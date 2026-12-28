"""Verify native playback start reports its actual result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function startNativePlaybackOutput()", "const started = window.playbackBridge.startNative", "Native playback started", "Native playback could not start", "onClicked: window.startNativePlaybackOutput()"):
        assert marker in QML, marker
    print("Issue #76 native playback start contract verified (5 checks)")
if __name__ == "__main__": main()
