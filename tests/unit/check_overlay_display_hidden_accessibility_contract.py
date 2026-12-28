"""Executable contract for hidden display status accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "overlayDisplayStatus"')
    block = QML[start:start + 1200]
    assert "hidden by user" in block
    assert "use Restore overlay when ready" in block
    print("Overlay display hidden accessibility contract verified (2 checks)")


if __name__ == "__main__":
    main()
