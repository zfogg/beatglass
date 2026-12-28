"""Contract checks for accessible state on Library playback actions."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def main() -> None:
    for object_name in ("openPlayback", "playSelectedTrack"):
        start = QML.index(f'objectName: "{object_name}"')
        block = QML[start : QML.index("\n", start)]
        assert "Accessible.value:" in block, object_name
        assert "unavailable; select an audio source" in block, object_name
        assert "unavailable; playback unavailable" in block, object_name
        assert "available; " in block, object_name
        assert "window.selectedName" in block, object_name

    start = QML.index('objectName: "reopenSelectedPlayback"')
    block = QML[start : QML.index("\n", start)]
    assert 'Accessible.value: "available; replace playback with " + window.selectedName' in block


if __name__ == "__main__":
    main()
