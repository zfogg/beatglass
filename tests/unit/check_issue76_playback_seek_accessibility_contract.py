"""Verify Library playback seek controls expose stable accessible names."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    assert 'objectName: "seekBackPlayback"' in QML
    assert 'seekSeconds.value === 5 ? "Seek backward five seconds"' in QML
    assert 'objectName: "seekForwardPlayback"' in QML
    assert 'seekSeconds.value === 5 ? "Seek forward five seconds"' in QML
    assert 'Accessible.role: Accessible.Button' in QML[QML.index('objectName: "seekBackPlayback"'):QML.index('objectName: "seekBackPlayback"') + 600]
    print("Issue #76 playback seek accessibility contract verified (5 checks)")

if __name__ == "__main__":
    main()
