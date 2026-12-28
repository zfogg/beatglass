#!/usr/bin/env python3
"""Portable contract for the Library recursive-return shortcut reset."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryRecursiveReturnShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Shift+B"' in block
    assert "recursiveResultsView.currentIndex = -1" in block
    assert 'search.text = ""' in block
    assert "browser.currentIndex = -1" in block
    assert "filter, entry selection, and selected source were cleared" in block
    assert "browser.forceActiveFocus()" in block


if __name__ == "__main__":
    main()
