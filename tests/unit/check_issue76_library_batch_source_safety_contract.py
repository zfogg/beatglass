#!/usr/bin/env python3
"""Portable contract for Library batch source safety guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchLastSource"')
    block = SOURCE[start : start + 900]
    assert "most recently verified published batch result" in block
    assert "source remains read-only" in block
    assert "No verified batch source has been published" in block


if __name__ == "__main__":
    main()
