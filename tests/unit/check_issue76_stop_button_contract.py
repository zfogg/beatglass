"""Verify the stop button shares the guarded playback stop path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "stopPlayback"' in QML
    assert 'onClicked: window.stopPlaybackWithRecovery("Playback stopped;' in QML
    print("Issue #76 stop button contract verified (2 checks)")
if __name__ == "__main__": main()
