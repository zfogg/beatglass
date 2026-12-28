"""Source contract for playback output refresh focus restoration."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "refreshPlaybackDevices"')
    source = QML[start:start + 800]
    assert "refreshDevices()" in source
    assert "playbackDevice.forceActiveFocus()" in source
    print("playback refresh focus contract: verified")

if __name__ == "__main__":
    main()
