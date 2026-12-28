"""Source contract for click-time playback source admission."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "reopenSelectedPlayback"')
    source = QML[start:start + 1200]
    assert "playbackMatchesSelection" in source
    assert "openSource(" in source
    assert "no longer needed" in source
    print("reopen playback admission contract: verified")

if __name__ == "__main__":
    main()
