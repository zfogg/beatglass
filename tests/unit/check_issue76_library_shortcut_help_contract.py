#!/usr/bin/env python3
"""Portable contract for visible Library shortcut help."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryShortcutHelp"')
    block = SOURCE[start : SOURCE.index("                }", start)]
    for shortcut in ("Ctrl+F", "Ctrl+Alt+L", "Ctrl+Alt+Shift+L", "Ctrl+Alt+Shift+B return now", "Ctrl+Alt+R", "Ctrl+Alt+Up", "Ctrl+Alt+S", "Ctrl+Alt+Backspace"):
        assert shortcut in block
    assert 'Accessible.role: Accessible.StaticText' in block
    assert "Keyboard shortcuts for filtering" in block
    tab = SOURCE[SOURCE.index('objectName: "libraryTabShortcut"') :]
    assert "Library tab focused." in tab


if __name__ == "__main__":
    main()
