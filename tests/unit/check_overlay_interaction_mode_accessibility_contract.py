"""Executable contract for interaction mode recovery accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayInteractionMode"')
    block = QML[start:QML.index('Accessible.role: Accessible.StaticText', start)]
    assert "Accessible.value" in block
    assert "recovery pending" in block
    print("Overlay interaction mode accessibility contract verified (2 checks)")


if __name__ == "__main__":
    main()
