"""Executable contract for display selection settings synchronization."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function persistOverlayDisplaySelection(index, name)")
    block = QML[start:QML.index("    function hideOverlayAndRestoreControls()", start)]
    assert "window.syncOverlaySettingsStateFromBridge()" in block
    assert block.index("window.syncOverlaySettingsStateFromBridge()") < block.index("window.overlayPreferredScreenIndex = index")
    print("Overlay display selection settings sync contract verified (2 checks)")


if __name__ == "__main__":
    main()
