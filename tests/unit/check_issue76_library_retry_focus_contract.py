#!/usr/bin/env python3
"""Portable contract for persisted recovery retry focus restoration."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "retryPersistedRecovery"')
    block = SOURCE[start : SOURCE.index('objectName: "discardAllPersistedRecovery"', start)]
    assert "storageRecovery.retrySelectedRun()" in block
    assert "retryPersistedRecovery.forceActiveFocus()" in block
    assert "forceActiveFocus()" in block


if __name__ == "__main__":
    main()
