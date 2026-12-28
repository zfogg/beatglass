"""Executable contract for hidden overlay geometry accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayGeometryStatus"')
    block = QML[start:start + 1500]
    assert "geometry revision" in block
    assert "hidden by user" in block
    assert "overlay is hidden by user request" in block
    print("Overlay geometry hidden accessibility contract verified (3 checks)")


if __name__ == "__main__":
    main()
