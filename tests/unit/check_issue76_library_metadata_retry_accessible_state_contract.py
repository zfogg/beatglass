#!/usr/bin/env python3
"""Portable contract for metadata retry accessibility state."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "retryMetadata"')
    block = SOURCE[start : SOURCE.index('objectName: "metadataErrorGuidance"', start)]
    assert 'Accessible.value: enabled ? "available; "' in block
    assert "retry cooldown active" in block
    assert "metadataRetryPending" in block


if __name__ == "__main__":
    main()
