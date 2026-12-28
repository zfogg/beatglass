#!/usr/bin/env python3
"""Portable contract for Library playback seek feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def button(name: str) -> str:
    start = SOURCE.index('objectName: "' + name + '"')
    return SOURCE[start - 80 : SOURCE.index("\n", start)]


def main() -> None:
    back = button("seekBackPlayback")
    forward = button("seekForwardPlayback")
    assert "id: seekBackPlayback" in back
    assert "Playback sought backward" in back
    assert "seekBackPlayback.forceActiveFocus()" in back
    assert "id: seekForwardPlayback" in forward
    assert "Playback sought forward" in forward
    assert "seekForwardPlayback.forceActiveFocus()" in forward


if __name__ == "__main__":
    main()
