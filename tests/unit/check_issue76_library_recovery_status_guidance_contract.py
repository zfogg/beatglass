#!/usr/bin/env python3
"""Portable contract for Library analysis recovery status guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisRecoveryStatus"')
    block = SOURCE[start : start + 800]
    assert "Review admission and queue status" in block
    assert "Retry or discard recovery" in block
    assert "No recovery reset has been performed" in block


if __name__ == "__main__":
    main()
