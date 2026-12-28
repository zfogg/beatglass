"""Verify pause/resume control reports the bridge result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function togglePlaybackPause()", "const changed = paused ? window.playbackBridge.resume() : window.playbackBridge.pause()", "Playback pause or resume failed", "onClicked: window.togglePlaybackPause()"):
        assert marker in QML, marker
    print("Issue #76 playback pause result contract verified (4 checks)")
if __name__ == "__main__": main()
