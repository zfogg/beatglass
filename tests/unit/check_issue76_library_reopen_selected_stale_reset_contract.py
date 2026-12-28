#!/usr/bin/env python3
"""Portable regression contract for the Library Reopen selected workflow."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("function reopenSelectedLibraryTrack()")
    block = SOURCE[start : SOURCE.index("    function activateEntry", start)]
    assert "window.playbackBridge.openSource" in block
    assert "if (accepted)" in block
    assert "previous visualization evidence is stale until fresh accepted analysis" in block


if __name__ == "__main__":
    main()
