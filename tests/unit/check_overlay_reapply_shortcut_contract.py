"""Verify the keyboard shortcut invokes persisted overlay restoration."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayReapplyShortcut"')
    block = QML[start:start + 1000]
    for marker in ('sequence: "Ctrl+Alt+Shift+R"', "reapplyOverlaySettingsAndRestore", "saved overlay display, size, position, and opacity"):
        assert marker in block, marker
    print("Overlay reapply shortcut contract verified (3 checks)")

if __name__ == "__main__":
    main()
