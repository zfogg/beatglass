#!/usr/bin/env python3
"""Portable contract for empty Library browser activation feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('id: browser')
    block = SOURCE[start : SOURCE.index("Keys.onBackspacePressed", start)]
    assert block.count("Choose a Library entry before activating.") == 3
    assert block.count("currentIndex >= 0") >= 3
    assert block.count("event.accepted = true") >= 3


if __name__ == "__main__":
    main()
