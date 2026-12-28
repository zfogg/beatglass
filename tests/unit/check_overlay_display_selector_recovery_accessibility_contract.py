"""Executable contract for display selector recovery accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayDisplay"')
    block = QML[start:QML.index("                        enabled:", start)]
    assert "Accessible.value" in block
    assert "recovery pending" in block
    assert "Recovery is pending" in block
    print("Overlay display selector recovery accessibility contract verified (3 checks)")


if __name__ == "__main__":
    main()
