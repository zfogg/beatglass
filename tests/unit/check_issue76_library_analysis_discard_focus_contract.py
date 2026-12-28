#!/usr/bin/env python3
"""Portable contract for Library analysis recovery discard focus."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "discardAnalysis"')
    block = SOURCE[start - 100 : SOURCE.index('objectName: "cancelAnalysis"', start)]
    assert "id: discardAnalysisButton" in block
    assert "discardAnalysisDialog.open()" in block
    assert "Confirm discard of analysis recovery" in block
    assert "onOpened: standardButton(Dialog.Cancel).forceActiveFocus()" in block
    assert "onRejected: discardAnalysisButton.forceActiveFocus()" in block
    assert "source audio will remain unchanged" in block


if __name__ == "__main__":
    main()
