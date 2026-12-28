#!/usr/bin/env python3
"""Portable contract for Library batch publication accessible value."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchPublicationSummary"')
    block = SOURCE[start : start + 1600]
    assert 'Accessible.value: visible ? text : "unavailable; no accepted items"' in block
    assert "No analysis batch is active" in block


if __name__ == "__main__":
    main()
