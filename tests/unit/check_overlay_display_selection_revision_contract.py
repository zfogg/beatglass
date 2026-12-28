"""Executable contract for display selection settings synchronization."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function persistOverlayDisplaySelection(index, name)")
    block = QML[start:QML.index("    function hideOverlayAndRestoreControls()", start)]
    restore = block.index("if (!window.restoreOverlayVisualStateFromBridge())")
    sync = block.index("window.syncOverlaySettingsStateFromBridge()")
    assert sync > restore
    assert sync < block.index("window.overlayPreferredScreenIndex = index")
    print("Overlay display selection revision contract verified (3 checks)")


if __name__ == "__main__":
    main()
