from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index('objectName: "overlayCaptureRecoveryAction"')
end = qml.index('objectName: "overlayEstimateAttribution"', start)
block = qml[start:end]

assert 'Retry overlay capture' in block
assert 'window.captureMonitorBridge.start()' in block
assert 'fresh accepted snapshot' in block
assert 'overlayLiveMonitoringState.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block

print("Overlay capture retry focus contract verified (5 checks)")
