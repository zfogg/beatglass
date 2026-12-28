"""Verify keyboard playback seek shortcuts honor source alignment."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    for marker in ("playbackSeekBackShortcut", "Alt+Left", "playbackSeekForwardShortcut", "Alt+Right", "playbackMatchesSelection", "Playback sought backward five seconds", "Playback sought forward five seconds"):
        assert marker in QML, marker
    print("Issue #76 playback seek shortcut contract verified (7 checks)")

if __name__ == "__main__":
    main()
