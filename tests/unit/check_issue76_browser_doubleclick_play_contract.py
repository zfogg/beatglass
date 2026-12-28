"""Verify double-clicking a browser audio item starts playback."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("onDoubleClicked: if (!fileIsDir)", "window.activateEntry(index); playSelectedTrack.click()"):
        assert marker in QML, marker
    print("Issue #76 browser double-click play contract verified (2 checks)")
if __name__ == "__main__": main()
