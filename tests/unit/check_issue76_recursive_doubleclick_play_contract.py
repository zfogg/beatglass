"""Verify double-clicking recursive audio starts playback."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("required property bool folder", "onDoubleClicked: if (!folder)", "onClicked(); playSelectedTrack.click()"):
        assert marker in QML, marker
    print("Issue #76 recursive double-click play contract verified (3 checks)")
if __name__ == "__main__": main()
