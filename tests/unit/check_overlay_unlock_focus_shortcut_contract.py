"""Verify the keyboard shortcut focuses the unlock-overlay action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayUnlockFocusShortcut"')
    block = QML[start:start + 800]
    for marker in ('sequence: "Ctrl+Alt+U"', "clickThrough", "unlockOverlay.forceActiveFocus()", "press Enter to restore interaction"):
        assert marker in block, marker
    print("Overlay unlock focus shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
