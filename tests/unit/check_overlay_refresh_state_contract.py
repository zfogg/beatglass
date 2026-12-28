"""Verify endpoint refresh exposes recovery readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'text: "Refresh overlay endpoint"',
    'Accessible.value: enabled ? (window.overlayDisplayRecoveryPending ? "refresh available; recovery pending" : "refresh available; ready") : "refresh unavailable"',
    'Accessible.description: enabled ? "Refresh available output endpoints before starting or retrying overlay monitoring."',
    'window.endpointSelectionBridge.refresh()',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay refresh state markers: " + ", ".join(missing))
print(f"Overlay refresh state contract verified ({len(required)} checks)")
