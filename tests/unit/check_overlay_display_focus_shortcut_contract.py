"""Verify the display-recovery shortcut focuses the overlay selector."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayDisplayFocusShortcut"')
    block = QML[start:start + 900]
    for marker in ('sequence: "Ctrl+Alt+D"', "navigation.currentIndex = 1", "overlayDisplay.forceActiveFocus()", "Overlay display selection required"):
        assert marker in block, marker
    print("Overlay display focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
