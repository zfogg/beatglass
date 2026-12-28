#!/usr/bin/env python3
"""Portable contract for Library analysis retry focus."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "retryAnalysis"')
    line = SOURCE[start - 180 : SOURCE.index("\n", start)]
    assert "id: retryAnalysis" in line
    assert "window.retryVisualizationAnalysis()" in SOURCE
    assert "retryAnalysis.forceActiveFocus()" in SOURCE
    function = SOURCE[SOURCE.index("function retryVisualizationAnalysis") :]
    assert "announceVisualizationRecovery" in function


if __name__ == "__main__":
    main()
