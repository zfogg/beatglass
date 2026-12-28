"""Executable contract for Restore action recovery accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "restoreOverlay"')
    block = QML[start:QML.index('objectName: "reapplyOverlaySettings"', start)]
    assert "Accessible.value" in block
    assert "available; recovery pending" in block
    print("Overlay restore accessibility contract verified (2 checks)")


if __name__ == "__main__":
    main()
