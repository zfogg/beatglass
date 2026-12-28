#!/usr/bin/env python3
"""Portable contract for Library reanalysis accessibility state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "reanalyzeInvalidatedCache"')
    block = SOURCE[start : SOURCE.index('objectName: "reanalyzeCacheDialog"', start)]
    assert "Accessible.value: enabled ?" in block
    assert "reanalysis required" in block
    assert "select a source" in block


if __name__ == "__main__":
    main()
