"""Verify persisted recovery selection state is visible and actionable."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(ROOT)
required = [
    'objectName: "persistedRecoverySelectionStatus"',
    'storageRecovery.selectedRunId !== ""',
    'storageRecovery.analysisRetryable ? " · retry available"',
    'objectName: "persistedRecoveryRuns"',
    'storageRecovery.selectRun(currentText)',
    'objectName: "discardPersistedRecovery"',
    'objectName: "retryPersistedRecovery"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise AssertionError("missing persisted recovery status markers: " + ", ".join(missing))
print(f"Persisted recovery selection status contract: {len(required)} checks passed")
