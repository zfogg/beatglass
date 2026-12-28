"""Executable contract for hide action accessibility state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index('objectName: "hideOverlay"')
    block = QML[start:QML.index('objectName: "quitBeatglass"', start)]
    assert "Accessible.value" in block
    assert "already hidden" in block
    assert "control-window fallback is active" in block
    print("Overlay hide accessibility contract verified (3 checks)")


if __name__ == "__main__":
    main()
