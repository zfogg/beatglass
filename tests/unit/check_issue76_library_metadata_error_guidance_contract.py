#!/usr/bin/env python3
"""Portable contract for actionable Library metadata error guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "metadataErrorGuidance"')
    block = SOURCE[start : SOURCE.index('objectName: "detailsAvailability"', start)]
    assert "Retry metadata" in block
    assert "Clear selection" in block
    assert "Accessible.description: text +" in block


if __name__ == "__main__":
    main()
