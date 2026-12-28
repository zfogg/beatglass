"""Verify persisted recovery selection is announced and remains keyboard-focused."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "persistedRecoveryRuns"',
    "id: persistedRecoveryRuns",
    "storageRecovery.selectRun(currentText)",
    "Selected persisted recovery run ",
    "Retry and discard controls are now available",
    "persistedRecoveryRuns.forceActiveFocus()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing recovery selection focus markers: " + ", ".join(missing))
print(f"Recovery selection focus contract verified ({len(required)} checks)")
