#!/usr/bin/env python3
"""Portable contract for Library cache lookup accessibility state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "lookupAnalysisCache"')
    block = SOURCE[start : SOURCE.index('objectName: "invalidateAnalysisCache"', start)]
    assert "Accessible.value: enabled ?" in block
    assert "identity fields complete" in block
    assert "enter content" in block


if __name__ == "__main__":
    main()
