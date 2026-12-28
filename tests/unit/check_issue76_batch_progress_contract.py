"""Executable contract for visible batch completion progress."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "analysisBatchProgressBar"')
block = qml[start:start + 1800]
for marker in ("batchCompletedCount", "batchFailedCount", "batchCancelledCount", "Accessible.role: Accessible.ProgressBar"):
    assert marker in block, marker
print("Issue #76 batch progress contract verified")
