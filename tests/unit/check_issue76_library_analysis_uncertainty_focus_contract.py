#!/usr/bin/env python3
"""Portable contract for focusing Library analysis uncertainty."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryAnalysisUncertaintyFocusShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Shift+8"' in block
    assert "analysisUncertainty.forceActiveFocus()" in block
    assert "announceVisualizationRecovery" in block
    assert "id: analysisUncertainty" in SOURCE
    assert "activeFocusOnTab: true" in SOURCE[SOURCE.index('objectName: "analysisUncertainty"') - 80 :]
    assert "Ctrl+Alt+Shift+8 analysis uncertainty" in SOURCE


if __name__ == "__main__":
    main()
