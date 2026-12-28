"""Verify Reopen selected is guarded and result-aware."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function reopenSelectedLibraryTrack()", "window.playbackMatchesSelection", "Selected Library source reopened for playback.", "Selected Library source could not be reopened for playback.", "onClicked: window.reopenSelectedLibraryTrack()"):
        assert marker in QML, marker
    print("Issue #76 reopen selected result contract verified (5 checks)")
if __name__ == "__main__": main()
