#!/usr/bin/env python3
"""Portable contract for focusing Library analysis admission status."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "libraryAdmissionStatusFocusShortcut"')
    block = SOURCE[start : SOURCE.index("    Shortcut {", start)]
    assert 'sequence: "Ctrl+Alt+Shift+X"' in block
    assert "analysisAdmissionStatus.forceActiveFocus()" in block
    assert "announceVisualizationRecovery" in block
    assert "id: analysisAdmissionStatus" in SOURCE
    assert "activeFocusOnTab: true" in SOURCE[SOURCE.index('objectName: "analysisAdmissionStatus"') - 80 :]
    assert "Ctrl+Alt+Shift+X admission status" in SOURCE


if __name__ == "__main__":
    main()
