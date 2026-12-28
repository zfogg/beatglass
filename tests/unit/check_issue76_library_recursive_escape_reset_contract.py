#!/usr/bin/env python3
"""Portable contract for recursive-results Escape reset."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("Keys.onEscapePressed: { window.clearSelectedAudio(); window.recursiveCatalogActive = false")
    block = SOURCE[start : SOURCE.index(" }", start) + 2]
    assert "recursiveResultsView.currentIndex = -1" in block
    assert 'search.text = ""' in block
    assert "browser.currentIndex = -1" in block
    assert "filter, entry selection, and selected source were cleared" in block
    assert "browser.forceActiveFocus()" in block
    assert "event.accepted = true" in block


if __name__ == "__main__":
    main()
