"""Verify persisted recovery selection exposes reset state to assistive UI."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "persistedRecoveryRuns"',
    'Accessible.name: "Persisted retryable analysis runs"',
    'storageRecovery.resetStatus !== undefined && storageRecovery.resetStatus !== ""',
    '"Selected persisted recovery status: " + storageRecovery.resetStatus',
    'objectName: "persistedRecoveryResetStatus"',
    'objectName: "selectedPersistedRecoveryResetStatus"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing recovery accessibility state markers: " + ", ".join(missing))
print(f"Recovery accessibility state contract verified ({len(required)} checks)")
