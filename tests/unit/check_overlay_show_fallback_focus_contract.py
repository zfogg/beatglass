"""Executable contract for focus on show fallback paths."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function showOverlayAndHideControls()")
    block = QML[start:QML.index("    function unlockOverlayAndRestoreFocus()", start)]
    assert block.count("overlayDisplay.forceActiveFocus()") >= 3
    assert "DJ overlay unavailable" in block
    assert "DJ overlay visual state unavailable" in block
    print("Overlay show fallback focus contract verified (3 checks)")


if __name__ == "__main__":
    main()
