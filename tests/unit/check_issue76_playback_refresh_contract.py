"""Verify playback output refresh announces its recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function refreshPlaybackOutputs()", "window.playbackBridge.refreshDevices()", "Playback outputs refreshed", "window.refreshPlaybackOutputs()"):
        assert marker in QML, marker
    print("Issue #76 playback output refresh contract verified (4 checks)")
if __name__ == "__main__": main()
