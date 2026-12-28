#!/usr/bin/env python3
"""Portable contract for Library indeterminate batch progress state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchProgressBar"')
    block = SOURCE[start : start + 1400]
    assert 'indeterminate ? "in progress; "' in block
    assert "batchCompletedCount" in block
    assert "batchCancelledCount" in block


if __name__ == "__main__":
    main()
