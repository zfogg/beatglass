#!/usr/bin/env python3
"""Portable contract for Library batch publication empty state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchPublicationSummary"')
    block = SOURCE[start : start + 1500]
    assert "no accepted items are available for publication" in block
    assert "terminal failures" in block


if __name__ == "__main__":
    main()
