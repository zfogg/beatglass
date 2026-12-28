#!/usr/bin/env python3
"""Portable contract for Escape recovery in the Library browser."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    marker = 'Keys.onEscapePressed: { window.clearSelectedAudio(); search.text = ""; browser.currentIndex = -1; search.forceActiveFocus();'
    assert marker in SOURCE
    assert "Library selection and filter cleared; all folder entries are visible." in SOURCE
    assert "event.accepted = true" in SOURCE[SOURCE.index(marker) : SOURCE.index(marker) + 300]


if __name__ == "__main__":
    main()
