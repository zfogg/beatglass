#!/usr/bin/env python3
"""Portable contract for persisted Library recovery count guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "persistedRecoveryStatus"')
    block = SOURCE[start : start + 1800]
    assert "retryableRunIds.length" in block
    assert "select one to retry or discard" in block
    assert "Recovery status and persisted retryable runs" in block


if __name__ == "__main__":
    main()
