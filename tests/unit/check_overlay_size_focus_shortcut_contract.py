"""Verify the keyboard shortcut focuses the overlay size selector."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlaySizeFocusShortcut"')
    block = QML[start:start + 900]
    for marker in ('sequence: "Ctrl+Alt+Z"', "navigation.currentIndex = 1", "overlaySize.forceActiveFocus()", "current size is"):
        assert marker in block, marker
    print("Overlay size focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
