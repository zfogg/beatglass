"""Verify batch recovery is visible from the full Library surface."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(ROOT)
required = [
    'objectName: "libraryBatchRecoveryBanner"',
    'window.analysisJobBridge.batchAcceptedCount',
    'window.analysisJobBridge.batchCompletedCount',
    'window.analysisJobBridge.batchFailedCount',
    'window.analysisJobBridge.batchCancelledCount',
    'Retry or discard the retained batch in the selected source panel',
    'objectName: "analysisRecoveryNextAction"',
    'retryAnalysisBatchButton.forceActiveFocus()',
    'discardAnalysisBatchButton.forceActiveFocus()',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise AssertionError("missing Library recovery banner markers: " + ", ".join(missing))
print(f"Library batch recovery banner contract: {len(required)} checks passed")
