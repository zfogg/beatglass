#!/usr/bin/env python3
"""Portable contract for the Library sort-order keyboard shortcut."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "librarySortShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start + 1)]
    assert 'sequence: "Ctrl+Alt+S"' in block
    assert "window.sortDescending = !window.sortDescending" in block
    assert "window.announceVisualizationRecovery" in block
    assert "sortOrder.forceActiveFocus()" in block
    assert 'objectName: "sortOrder"' in SOURCE


if __name__ == "__main__":
    main()
