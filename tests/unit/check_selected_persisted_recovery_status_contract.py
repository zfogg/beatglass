"""Verify selected persisted recovery exposes reset status and announcements."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "selectedPersistedRecoveryResetStatus"',
    'storageRecovery.resetStatus',
    'window.announceVisualizationRecovery("Persisted recovery retry admitted; reset status cleared.")',
    'window.announceVisualizationRecovery("Persisted recovery discarded; selected retry state cleared.")',
    'objectName: "retryPersistedRecovery"',
    'objectName: "discardPersistedRecovery"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing selected persisted recovery status markers: " + ", ".join(missing))
print(f"Selected persisted recovery status contract verified ({len(required)} checks)")
