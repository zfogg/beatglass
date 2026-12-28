"""Executable contract for opacity recovery accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayOpacity"')
    block = QML[start:QML.index('objectName: "overlayDisplayControls"', start)]
    assert "Accessible.value" in block
    assert "recovery pending" in block
    assert "Recovery is pending" in block
    print("Overlay opacity accessibility contract verified (3 checks)")


if __name__ == "__main__":
    main()
