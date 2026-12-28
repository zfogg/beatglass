#!/usr/bin/env python3
"""Portable contract for empty-state Library folder chooser feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "chooseFolderEmpty"')
    block = SOURCE[start : SOURCE.index("                        }", start)]
    assert "folderPicker.open()" in block
    assert "Choose a Library folder dialog opened from the empty state." in block
    assert "chooseFolderEmpty.forceActiveFocus()" in block
    assert "Accessible.description" in block


if __name__ == "__main__":
    main()
