#!/usr/bin/env python3
"""Portable regression contract for clearing stale evidence on analysis retry."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("function retryVisualizationAnalysis()")
    block = SOURCE[start : SOURCE.index("    function ", start + 1)]
    assert "window.analysisJobBridge.retry()" in block
    assert "storageRecovery.retryAnalysis()" in block
    assert block.count("clearVisualizationForCaptureState") == 2
    assert "previous visualization evidence is stale until completion" in block


if __name__ == "__main__":
    main()
