"""Verify the keyboard shortcut focuses the click-through control."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayClickThroughFocusShortcut"')
    block = QML[start:start + 950]
    for marker in ('sequence: "Ctrl+Alt+K"', "navigation.currentIndex = 1", "clickThroughToggle.forceActiveFocus()", "current mode is"):
        assert marker in block, marker
    print("Overlay click-through focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
