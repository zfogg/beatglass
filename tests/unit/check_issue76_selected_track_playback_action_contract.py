"""Verify the Library has a direct selected-track playback action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "playSelectedTrack"')
    block = QML[start:start + 1300]
    for marker in ("Play selected Library track", "openSource", "Playing selected Library source", "Accessible.role: Accessible.Button", "playSelectedTrack.forceActiveFocus()"):
        assert marker in block, marker
    assert 'window.playbackBridge.epoch + 1' in QML[QML.index('objectName: "openPlayback"'):QML.index('objectName: "openPlayback"') + 800]
    print("Issue #76 selected-track playback action contract verified (6 checks)")

if __name__ == "__main__":
    main()
