#!/usr/bin/env python3
"""Portable contract for Library batch result recovery guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchLastResult"')
    block = SOURCE[start : start + 900]
    assert "Review batch status" in block
    assert "retry or discard recovery" in block
    assert "No batch analysis result is available" in block


if __name__ == "__main__":
    main()
