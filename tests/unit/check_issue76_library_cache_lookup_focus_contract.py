#!/usr/bin/env python3
"""Portable contract for Library cache lookup feedback and focus recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "lookupAnalysisCache"')
    block = SOURCE[start : SOURCE.index('objectName: "invalidateAnalysisCache"', start)]
    assert "storageRecovery.findCached" in block
    assert "Cache lookup requested" in block
    assert "lookupAnalysisCache.forceActiveFocus()" in block


if __name__ == "__main__":
    main()
