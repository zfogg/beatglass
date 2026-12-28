"""Executable contract for persisted analysis recovery guidance."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "analysisRecoveryNextAction"')
block = qml[start:start + 1400]
for marker in ("Cancelled", "Failed", "Retry batch", "Discard batch", "without changing source audio"):
    assert marker in block, marker
print("Issue #76 analysis recovery next-action contract verified")
