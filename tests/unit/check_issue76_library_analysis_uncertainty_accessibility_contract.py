#!/usr/bin/env python3
"""Portable contract for Library analysis uncertainty guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisUncertainty"')
    block = SOURCE[start : SOURCE.index('objectName: "analysisFreshness"', start)]
    assert "provisional" in block
    assert "source-linked analysis is accepted" in block


if __name__ == "__main__":
    main()
