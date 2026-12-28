#!/usr/bin/env python3
"""Portable contract for Library batch discard accessibility state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "discardAnalysisBatch"')
    block = SOURCE[start : start + 1100]
    assert 'enabled ? "available; "' in block
    assert "unavailable;" in block
    assert "accepted items" in block
    assert "without changing source audio" in block


if __name__ == "__main__":
    main()
