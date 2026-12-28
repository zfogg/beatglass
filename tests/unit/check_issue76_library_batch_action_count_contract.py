#!/usr/bin/env python3
"""Portable contract for Library batch action count guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisBatchActionStatus"')
    block = SOURCE[start : start + 1400]
    assert "batchAcceptedCount" in block
    assert "accepted item(s) are represented" in block
    assert "retain source audio" in block


if __name__ == "__main__":
    main()
