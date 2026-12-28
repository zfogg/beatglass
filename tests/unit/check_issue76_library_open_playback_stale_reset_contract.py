#!/usr/bin/env python3
"""Portable regression contract for opening playback and stale evidence."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "openPlayback"')
    block = SOURCE[start : SOURCE.index('objectName: "playSelectedTrack"', start)]
    assert "const accepted = window.playbackBridge.openSource" in block
    assert "if (accepted) window.clearVisualizationForCaptureState" in block
    assert "previous visualization evidence is stale until fresh accepted analysis" in block


if __name__ == "__main__":
    main()
