"""Verify the overlay monitoring action exposes live state and recovery state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayMonitoringAction"',
    'Accessible.value: (window.captureMonitorBridge ? window.captureMonitorBridge.status : "unavailable")',
    'window.overlayDisplayRecoveryPending ? "; recovery pending" : "; ready"',
    'window.captureMonitorBridge.status === "Monitoring"',
    'ToolTip.text: Accessible.description + " Current settings revision: " + window.overlaySettingsRevision + "."',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay monitoring action state markers: " + ", ".join(missing))
print(f"Overlay monitoring action state contract verified ({len(required)} checks)")
