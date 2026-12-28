#!/usr/bin/env python3
"""Portable contract for the visible Library metadata retry action."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "retryMetadata"')
    block = SOURCE[start - 80 : SOURCE.index("                        }", start)]
    assert "id: retryMetadata" in block
    assert "window.metadataBridge.inspect(window.selectedAudioUrl)" in block
    assert "Metadata retry requested for" in block
    assert "retryMetadata.forceActiveFocus()" in block
    assert 'visible: window.selectedAudioUrl.toString() !== ""' in block
    assert 'window.metadataStatus.indexOf("Error:") === 0' in block


if __name__ == "__main__":
    main()
