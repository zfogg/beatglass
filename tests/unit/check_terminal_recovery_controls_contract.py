"""Verify terminal retry/discard controls keep confirmation, focus, and accessibility."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "discardPersistedRecovery"',
    "discardRecoveryDialog.open()",
    "This removes only the retry record.",
    "discardPersistedRecoveryButton.forceActiveFocus()",
    'objectName: "retryPersistedRecovery"',
    "activeFocusOnTab: true",
    "storageRecovery.retrySelectedRun(); forceActiveFocus()",
    "Accessible.name: \"Retry selected persisted analysis run\"",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing terminal recovery control markers: " + ", ".join(missing))
print(f"Terminal recovery controls contract verified ({len(required)} checks)")
