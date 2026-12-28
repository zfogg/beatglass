"""Verify the DJ workspace exposes source, monitoring, health, and routing controls."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
required = [
    'objectName: "monitoringControls"',
    'objectName: "toggleMonitoring"',
    'objectName: "monitoringStatusGroup"',
    'objectName: "liveSourceSelector"',
    'objectName: "refreshLiveSources"',
    'objectName: "captureHealthStatus"',
    'objectName: "outputRoutingStatus"',
    'endpointSelectionBridge.select(currentValue.id)',
    'captureMonitorBridge.start()',
    'monitor-only system output capture',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("missing DJ/live control markers: " + ", ".join(missing))
print("DJ/live controls contract: verified")
