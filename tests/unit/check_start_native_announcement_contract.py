"""Source contract for native playback start announcement."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "startNativePlayback"')
    source = QML[start:start + 1300]
    assert "startNative(" in source
    assert "Native playback start requested" in source
    assert "playbackDevice.currentIndex >= 0" in source
    print("start native announcement contract: verified")

if __name__ == "__main__":
    main()
