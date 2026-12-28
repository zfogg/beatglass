"""Verify the pause shortcut uses the result-aware playback path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "playbackPauseShortcut"' in QML
    assert 'onActivated: window.togglePlaybackPause()' in QML
    print("Issue #76 pause shortcut result contract verified (2 checks)")
if __name__ == "__main__": main()
