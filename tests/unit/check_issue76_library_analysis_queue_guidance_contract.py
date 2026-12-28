#!/usr/bin/env python3
"""Portable contract for Library analysis queue recovery guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisQueueProgress"')
    block = SOURCE[start : start + 1800]
    assert "Use Cancel, Retry, or discard recovery according to the reported state" in block
    assert "Analysis queue progress is unavailable" in block


if __name__ == "__main__":
    main()
