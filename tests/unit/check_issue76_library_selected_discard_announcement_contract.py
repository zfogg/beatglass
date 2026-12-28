#!/usr/bin/env python3
"""Portable contract for selected persisted-recovery discard confirmation."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("id: discardPersistedRecoveryButton")
    block = SOURCE[start : SOURCE.index('objectName: "retryPersistedRecovery"', start)]
    assert "discardRecoveryDialog.open()" in block
    assert "selected saved recovery run" in block
    assert "source audio remains unchanged" in block


if __name__ == "__main__":
    main()
