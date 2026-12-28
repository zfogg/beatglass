"""Verify the keyboard shortcut focuses the hide-overlay action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayHideFocusShortcut"')
    block = QML[start:start + 700]
    for marker in ('sequence: "Ctrl+Alt+J"', "navigation.currentIndex = 1", "hideOverlay.forceActiveFocus()", "Hide overlay control focused"):
        assert marker in block, marker
    print("Overlay hide focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
