#!/usr/bin/env python3
"""Portable regression contract for playing a selected Library source."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("function playSelectedLibraryTrack()")
    block = SOURCE[start : SOURCE.index("    function activateEntry", start)]
    assert block.count("const accepted = window.playbackBridge.openSource") == 2
    assert block.count("clearVisualizationForCaptureState") == 2
    assert "fresh accepted analysis" in block


if __name__ == "__main__":
    main()
