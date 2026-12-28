"""Verify the keyboard shortcut resets opacity through the native bridge."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayOpacityResetShortcut"')
    block = QML[start:start + 1400]
    for marker in ('sequence: "Ctrl+Alt+Shift+O"', "const resetOpacity = 0.9", "setOpacity(resetOpacity)", "persisted opacity remains active"):
        assert marker in block, marker
    print("Overlay opacity reset contract verified (4 checks)")

if __name__ == "__main__":
    main()
