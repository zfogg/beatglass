#!/usr/bin/env python3
"""Portable regression contract for clearing stale evidence on persisted retry."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

SOURCE = read_desktop_qml()


def main() -> None:
    start = SOURCE.index("storageRecovery.retrySelectedRun()", SOURCE.index('objectName: "retryPersistedRecovery"'))
    block = SOURCE[start : start + 800]
    assert "window.clearVisualizationForCaptureState" in block
    assert "previous visualization evidence is stale until completion" in block


if __name__ == "__main__":
    main()
