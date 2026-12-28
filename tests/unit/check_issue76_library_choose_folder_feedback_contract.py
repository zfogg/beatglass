#!/usr/bin/env python3
"""Portable contract for Library folder chooser feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "chooseFolder"')
    block = SOURCE[start - 60 : SOURCE.index(" }", start)]
    assert "folderPicker.open()" in block
    assert "Choose a Library folder dialog opened." in block
    assert "chooseFolder.forceActiveFocus()" in block
    assert "activeFocusOnTab: true" in block


if __name__ == "__main__":
    main()
