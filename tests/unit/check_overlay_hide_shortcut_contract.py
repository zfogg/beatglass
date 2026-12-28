"""Verify the keyboard shortcut toggles the overlay hide/restore path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayHideShortcut"')
    block = QML[start:start + 1100]
    for marker in ('sequence: "Ctrl+Alt+H"', "window.overlayHiddenByUser", "showOverlayAndHideControls", "hideOverlayAndRestoreControls"):
        assert marker in block, marker
    print("Overlay hide shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
