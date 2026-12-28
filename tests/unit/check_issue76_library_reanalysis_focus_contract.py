#!/usr/bin/env python3
"""Portable contract for cache reanalysis confirmation focus recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "reanalyzeInvalidatedCache"')
    block = SOURCE[start : SOURCE.index('objectName: "invalidateCacheDialog"', start)]
    assert "reanalyzeCacheDialog.open()" in block
    dialog = SOURCE[SOURCE.index('objectName: "reanalyzeCacheDialog"') : SOURCE.index('objectName: "invalidateCacheDialog"')]
    assert "standardButton(Dialog.Cancel).forceActiveFocus()" in dialog
    assert "reanalyzeInvalidatedCache.forceActiveFocus()" in dialog
    assert "source audio remains unchanged" in dialog


if __name__ == "__main__":
    main()
