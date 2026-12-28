"""Source contract for successful seek announcement."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "seekToFrame"')
    source = QML[start:start + 1200]
    assert "seek(seekFrame.value" in source
    assert "Playback seek requested to frame" in source
    assert "Seek is no longer available" in source
    print("seek announcement contract: verified")

if __name__ == "__main__":
    main()
