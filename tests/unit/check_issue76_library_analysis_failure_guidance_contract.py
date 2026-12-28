#!/usr/bin/env python3
"""Portable contract for Library analysis failure recovery guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisFailureReason"')
    block = SOURCE[start : start + 700]
    assert "Retry analysis" in block
    assert "discard recovery" in block
    assert "No analysis failure has been reported" in block


if __name__ == "__main__":
    main()
