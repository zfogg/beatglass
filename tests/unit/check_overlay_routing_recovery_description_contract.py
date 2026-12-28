"""Executable contract for routing recovery description."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayRoutingControls"')
    block = QML[start:QML.index('objectName: "clickThrough"', start)]
    assert "Accessible.description" in block
    assert "Recovery is pending" in block
    print("Overlay routing recovery description contract verified (2 checks)")


if __name__ == "__main__":
    main()
