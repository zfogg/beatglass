#!/usr/bin/env python3
"""Portable regression contract for clearing stale evidence on admitted cancel."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "cancelAdmittedAnalysis"')
    block = SOURCE[start : SOURCE.index('objectName: "retryAdmittedAnalysis"', start)]
    assert "storageRecovery.cancelAnalysis()" in block
    assert "window.clearVisualizationForCaptureState" in block
    assert "previous visualization evidence is stale until a replacement accepted snapshot" in block


if __name__ == "__main__":
    main()
