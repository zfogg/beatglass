"""Verify single queue progress and batch status share persisted recovery errors."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "analysisQueueProgress"',
    '" · recovery: " + storageRecovery.analysisError',
    'objectName: "analysisBatchStatus"',
    'objectName: "cancelAdmittedAnalysis"',
    'objectName: "retryAdmittedAnalysis"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing queue recovery control markers: " + ", ".join(missing))
print(f"Queue control recovery error contract verified ({len(required)} checks)")
