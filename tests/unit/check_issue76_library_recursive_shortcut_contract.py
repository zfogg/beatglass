#!/usr/bin/env python3
"""Portable contract for the recursive Library catalog shortcut."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryRecursiveCatalogShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+R"' in block
    assert "window.browseFolder.toString()" in block
    assert "!window.recursiveCatalogActive" in block
    assert "addFolderRecursively.click()" in block
    assert "announceVisualizationRecovery" in block
    assert "window.recursiveCatalogRows = window.libraryCatalogBridge.browseRecursive" in SOURCE


if __name__ == "__main__":
    main()
