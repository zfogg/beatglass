"""Executable contract for quit action accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "quitBeatglass"')
    block = QML[start:QML.index('objectName: "overlayRoutingControls"', start)]
    assert "Accessible.value" in block
    assert "overlay settings retained" in block
    print("Overlay quit accessibility contract verified (2 checks)")


if __name__ == "__main__":
    main()
