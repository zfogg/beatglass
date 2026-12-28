#!/usr/bin/env python3
"""Portable regression contract for clearing stale Library analysis on queue."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analyzeSelectedAudio"')
    block = SOURCE[start : SOURCE.index('objectName: "metadataStatus"', start)]
    assert "const accepted = window.analysisJobBridge.submitSelectedFile" in block
    assert "if (accepted)" in block
    assert "previous visualization evidence is stale until completion" in block


if __name__ == "__main__":
    main()
