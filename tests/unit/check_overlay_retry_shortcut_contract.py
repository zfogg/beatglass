"""Verify the keyboard shortcut retries an unavailable overlay safely."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayRetryShortcut"')
    block = QML[start:start + 950]
    for marker in ('sequence: "Ctrl+Alt+Y"', "!window.overlayBridge.available", "showOverlayAndHideControls", "control window remains visible"):
        assert marker in block, marker
    print("Overlay retry shortcut contract verified (4 checks)")

if __name__ == "__main__":
    main()
