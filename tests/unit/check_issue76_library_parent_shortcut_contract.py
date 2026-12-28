#!/usr/bin/env python3
"""Portable contract for Library parent-folder keyboard navigation."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryParentFolderShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Up"' in block
    assert "files.parentFolder.toString()" in block
    assert "window.clearSelectedAudio()" in block
    assert "window.browseFolder = files.parentFolder" in block
    assert 'search.text = ""' in block
    assert "window.recursiveCatalogActive = false" in block
    assert "browser.forceActiveFocus()" in block
    assert "announceVisualizationRecovery" in block


if __name__ == "__main__":
    main()
