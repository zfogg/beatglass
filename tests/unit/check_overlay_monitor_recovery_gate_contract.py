"""Executable contract for monitor recovery visual-state gating."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function recoverOverlayAfterDisplayChange()")
    block = QML[start:QML.index("    function forgetUnavailableOverlayDisplay()", start)]
    marker = "persisted visual state could not be reapplied"
    assert marker in block
    assert "overlayDisplaySelectionRequired = true" in block
    assert block.index("overlayDisplaySelectionRequired = true") < block.index(marker)
    print("Overlay monitor recovery gate contract verified (3 checks)")


if __name__ == "__main__":
    main()
