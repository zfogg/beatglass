"""Verify action-group accessibility reports the same settings revision as summary."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayActions"',
    'settings revision " + window.overlaySettingsRevision',
    'objectName: "overlaySettingsSummary"',
    'window.overlayDisplayRecoveryPending',
    'window.overlayHiddenByUser',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay action revision markers: " + ", ".join(missing))
if qml.count('settings revision " + window.overlaySettingsRevision') < 2:
    raise SystemExit("actions and summary must report the same settings revision")
print(f"Overlay action revision contract verified ({len(required)} checks)")
