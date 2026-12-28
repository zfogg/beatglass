"""Verify Library seek availability is synchronized with playback/source state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "playbackSeekActionStatus"')
    block = QML[start - 500:start + 1200]
    for marker in ("Seek unavailable while playback is stopped", "selected source is reopened", "Seek ready for the selected source", "source audio frames", "Accessible.role: Accessible.Status"):
        assert marker in block, marker
    print("Issue #76 playback seek action status contract verified (5 checks)")

if __name__ == "__main__":
    main()
