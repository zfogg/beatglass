"""Executable contract for invalid display selection gating."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function persistOverlayDisplaySelection(index, name)")
    block = QML[start:QML.index("    function hideOverlayAndRestoreControls()", start)]
    marker = "index < 0 || index >= window.overlayBridge.screenNames.length"
    section = block[block.index(marker):block.index("        if (!window.overlayBridge.moveToScreen", block.index(marker))]
    assert "overlayDisplaySelectionRequired = true" in section
    assert "overlayDisplay.forceActiveFocus()" in section
    print("Overlay invalid selection gate contract verified (2 checks)")


if __name__ == "__main__":
    main()
