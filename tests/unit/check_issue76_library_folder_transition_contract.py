#!/usr/bin/env python3
"""Portable contract for Library folder transitions clearing stale selection."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("FolderDialog {")
    block = SOURCE[start:]
    assert "window.clearSelectedAudio()" in block
    assert "window.browseFolder = selectedFolder" in block
    assert "browser.currentIndex = -1" in block
    assert "window.recursiveCatalogActive = false" in block
    assert "browser.forceActiveFocus()" in block
    assert "Library folder selection canceled" in block


if __name__ == "__main__":
    main()
