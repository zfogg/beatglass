#!/usr/bin/env python3
"""Portable contract for the visible Library clear-selection action."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "clearSelectedAudio"')
    block = SOURCE[start - 80 : SOURCE.index("                        }", start)]
    assert "id: clearSelectedAudio" in block
    assert "window.clearSelectedAudio()" in block
    assert "function clearSelectedAudio()" in SOURCE
    assert "clearSelectedAudio.forceActiveFocus()" in block
    assert "enabled: window.selectedName !== \"\"" in block


if __name__ == "__main__":
    main()
