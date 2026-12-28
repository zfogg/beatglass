#!/usr/bin/env python3
"""Portable contract for Library analysis provenance guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisProvenance"')
    block = SOURCE[start : start + 900]
    assert "evidence provenance" in block
    assert "unavailable until analysis is queued" in block


if __name__ == "__main__":
    main()
