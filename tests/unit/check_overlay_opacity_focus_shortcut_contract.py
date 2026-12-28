"""Verify the keyboard shortcut focuses the overlay opacity slider."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayOpacityFocusShortcut"')
    block = QML[start:start + 900]
    for marker in ('sequence: "Ctrl+Alt+L"', "navigation.currentIndex = 1", "overlayOpacityControl.forceActiveFocus()", "current value is"):
        assert marker in block, marker
    print("Overlay opacity focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
