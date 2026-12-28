#!/usr/bin/env python3
"""Portable contract for admitted analysis recovery focus."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "cancelAdmittedAnalysis"')
    block = SOURCE[start : SOURCE.index('objectName: "analysisCacheLookupControls"', start)]
    assert "cancelAdmittedAnalysis.forceActiveFocus()" in block
    assert "retryAdmittedAnalysis.forceActiveFocus()" in block
    assert "storageRecovery.cancelAnalysis()" in block
    assert "window.retryVisualizationAnalysis()" in block


if __name__ == "__main__":
    main()
