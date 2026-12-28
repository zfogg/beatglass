#!/usr/bin/env python3
"""Portable contract for Library analysis freshness guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisFreshness"')
    block = SOURCE[start : SOURCE.index('objectName: "analysisProvenance"', start)]
    assert "source-linked presentation" in block
    assert "Wait for accepted source-linked analysis" in block


if __name__ == "__main__":
    main()
