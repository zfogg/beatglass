#!/usr/bin/env python3
"""Portable contract for Library batch queue status recovery guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchStatus"')
    block = SOURCE[start : start + 2400]
    assert "Rejected work indicates admission limits" in block
    assert "terminal failures use Retry or discard recovery" in block
    assert "Batch queue status is unavailable" in block


if __name__ == "__main__":
    main()
