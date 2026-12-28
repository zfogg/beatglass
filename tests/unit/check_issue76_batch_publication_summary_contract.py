"""Executable contract for verified batch publication presentation."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "analysisBatchPublicationSummary"')
block = qml[start:start + 1400]
for marker in ("batchResultsPublished", "batchQueuedCount", "batchFailedCount", "batchCancelledCount", "after verification"):
    assert marker in block, marker
print("Issue #76 batch publication summary contract verified")
