#!/usr/bin/env python3
"""Portable contract for focusing Library recursive catalog action."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryRecursiveFocusShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Shift+Z"' in block
    assert "!window.recursiveCatalogActive" in block
    assert "addFolderRecursively.forceActiveFocus()" in block
    assert "announceVisualizationRecovery" in block
    assert "Ctrl+Alt+Shift+Z recursive action" in SOURCE


if __name__ == "__main__":
    main()
