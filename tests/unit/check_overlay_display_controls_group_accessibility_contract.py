"""Executable contract for display controls group recovery state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayDisplayControls"')
    block = QML[start:QML.index('objectName: "overlayDisplay"', start)]
    assert "recovery pending" in block
    assert "hidden by user" in block
    assert "Recovery is pending" in block
    print("Overlay display controls group accessibility contract verified (3 checks)")


if __name__ == "__main__":
    main()
