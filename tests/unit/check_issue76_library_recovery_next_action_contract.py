#!/usr/bin/env python3
"""Portable contract for Library terminal recovery next-action guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "analysisRecoveryNextAction"')
    block = SOURCE[start : start + 1000]
    assert "batchAcceptedCount" in block
    assert "retried" in block
    assert "without changing source audio" in block


if __name__ == "__main__":
    main()
