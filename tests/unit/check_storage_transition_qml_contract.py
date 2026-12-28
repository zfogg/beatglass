"""Verify storage open/close failures are visible and actionable in QML."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "storageTransitionStatus"',
    'storageRecovery.status === "Opening storage"',
    'storageRecovery.status === "Storage closed"',
    'storageRecovery.status.indexOf("Storage error:") === 0',
    '"Storage transition: " + storageRecovery.status',
    'Accessible.role: Accessible.Status',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing storage transition QML markers: " + ", ".join(missing))
print(f"Storage transition QML contract verified ({len(required)} checks)")
