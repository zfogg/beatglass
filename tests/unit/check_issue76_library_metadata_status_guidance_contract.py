#!/usr/bin/env python3
"""Portable contract for Library metadata status recovery guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "metadataStatus"')
    block = SOURCE[start : start + 800]
    assert 'metadataStatus.indexOf("Error:")' in block
    assert "Retry metadata is available" in block


if __name__ == "__main__":
    main()
