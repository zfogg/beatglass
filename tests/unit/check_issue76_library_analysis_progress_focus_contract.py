#!/usr/bin/env python3
"""Portable contract for focusing Library analysis progress."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryAnalysisProgressFocusShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Shift+G"' in block
    assert "analysisProgress.forceActiveFocus()" in block
    assert "announceVisualizationRecovery" in block
    assert "id: analysisProgress" in SOURCE
    assert "activeFocusOnTab: true" in SOURCE[SOURCE.index('objectName: "analysisProgress"') - 80 :]
    assert "Ctrl+Alt+Shift+G analysis progress" in SOURCE


if __name__ == "__main__":
    main()
