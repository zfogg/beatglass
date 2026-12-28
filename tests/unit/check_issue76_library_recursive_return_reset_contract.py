#!/usr/bin/env python3
"""Portable contract for the recursive return-button reset."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('id: returnToFolderBrowser')
    block = SOURCE[start : SOURCE.index('objectName: "recursiveResultsFrame"', start)]
    assert "window.recursiveCatalogActive = false" in block
    assert "recursiveResultsView.currentIndex = -1" in block
    assert 'search.text = ""' in block
    assert "browser.currentIndex = -1" in block
    assert "filter, entry selection, and selected source were cleared" in block
    assert "browser.forceActiveFocus()" in block


if __name__ == "__main__":
    main()
