#!/usr/bin/env python3
"""Portable contract for Library batch progress counts."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchProgressBar"')
    block = SOURCE[start : start + 1300]
    assert "batchCompletedCount" in block
    assert "batchFailedCount" in block
    assert "batchCancelledCount" in block
    assert "% complete;" in block


if __name__ == "__main__":
    main()
