"""Verify batch retry/discard controls preserve keyboard focus and recovery announcements."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "retryAnalysisBatch"',
    "retryAnalysisBatchButton.forceActiveFocus()",
    'objectName: "discardAnalysisBatch"',
    "discardAnalysisBatchButton.forceActiveFocus()",
    "onRejected: discardAnalysisBatchButton.forceActiveFocus()",
    "Confirmation is required; focus returns here after the dialog.",
    "Analysis batch retry queued; focus will return",
    "Analysis batch recovery discarded; focus remains",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing batch recovery focus markers: " + ", ".join(missing))
print(f"Batch recovery focus contract verified ({len(required)} checks)")
