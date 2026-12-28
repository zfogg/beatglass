#!/usr/bin/env python3
"""Portable contract for Library analysis readiness messaging."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "detailsAvailability"')
    block = SOURCE[start : SOURCE.index('objectName: "analysisUncertainty"', start)]
    assert "libraryAnalysisResultReady" in block
    assert "source-linked and ready" in block
    assert "provisional" in block


if __name__ == "__main__":
    main()
