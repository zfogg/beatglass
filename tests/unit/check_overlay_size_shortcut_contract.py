"""Verify the keyboard shortcut cycles native overlay size presets safely."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlaySizeShortcut"')
    block = QML[start:start + 1500]
    for marker in ('sequence: "Ctrl+Alt+O"', "window.overlayPreferredSizeIndex + 1", "window.overlayBridge.resizeOverlay", "persisted size remains active"):
        assert marker in block, marker
    print("Overlay size shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
