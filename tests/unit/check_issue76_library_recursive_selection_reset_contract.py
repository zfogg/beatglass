#!/usr/bin/env python3
"""Portable contract for clearing selection when leaving recursive results."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    assert SOURCE.count("window.clearSelectedAudio()") >= 3
    assert "filter, entry selection, and selected source were cleared" in SOURCE
    assert 'objectName: "libraryRecursiveReturnShortcut"' in SOURCE
    assert 'objectName: "returnToFolderBrowser"' in SOURCE


if __name__ == "__main__":
    main()
