"""Verify live monitoring status names recovery readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayLiveMonitoringState"',
    'Accessible.name: "Overlay live monitoring state, " + (window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")',
    'window.liveBridge.status === "Tracking"',
    '"Overlay monitoring unavailable"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay live name markers: " + ", ".join(missing))
print(f"Overlay live name contract verified ({len(required)} checks)")
