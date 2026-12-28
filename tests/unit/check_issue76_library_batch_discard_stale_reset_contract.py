#!/usr/bin/env python3
"""Portable regression contract for clearing stale evidence on batch discard."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "discardAnalysisBatchDialog"')
    block = SOURCE[start : start + 1600]
    assert "window.analysisJobBridge.discardBatch()" in block
    assert "window.clearVisualizationForCaptureState" in block
    assert "previous visualization evidence is stale until a new accepted result" in block


if __name__ == "__main__":
    main()
