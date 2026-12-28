"""Verify retained-settings status names expose recovery state and revision."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlaySettingsRetentionStatus"',
    'Accessible.name: "Overlay settings retention, " + (window.overlayDisplayRecoveryPending ? "recovery pending" : "ready") + ", revision " + window.overlaySettingsRevision',
    'Accessible.value: text + "; settings revision " + window.overlaySettingsRevision',
    '"Overlay settings retained while recovery is pending"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay retention name markers: " + ", ".join(missing))
print(f"Overlay retention state name contract verified ({len(required)} checks)")
