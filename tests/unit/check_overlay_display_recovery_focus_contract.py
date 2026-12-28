"""Executable contract for display recovery focus."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function recoverOverlayAfterDisplayChange()")
    block = QML[start:QML.index("    function forgetUnavailableOverlayDisplay()", start)]
    assert block.count("overlayDisplay.forceActiveFocus()") >= 2
    assert "persisted visual state could not be reapplied" in block
    assert "overlayDisplaySelectionRequired = true" in block
    print("Overlay display recovery focus contract verified (3 checks)")


if __name__ == "__main__":
    main()
