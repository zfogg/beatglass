#!/usr/bin/env python3
"""Portable contract for bulk persisted-recovery discard confirmation."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index('objectName: "discardAllPersistedRecovery"')
    block = SOURCE[start : SOURCE.index('objectName: "discardAllRecoveryDialog"', start)]
    assert "discardAllRecoveryDialog.open()" in block
    assert "source audio remains unchanged" in block
    assert "discardAllPersistedRecovery" in SOURCE[SOURCE.index('objectName: "discardAllRecoveryDialog"') :]


if __name__ == "__main__":
    main()
