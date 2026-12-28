"""Verify Play selected uses a guarded result-aware action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function playSelectedLibraryTrack()", "window.playbackBridge.openSource(window.selectedAudioUrl", "Playing selected Library source", "window.playSelectedLibraryTrack()"):
        assert marker in QML, marker
    print("Issue #76 play selected track action contract verified (4 checks)")
if __name__ == "__main__": main()
