from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayLiveMonitoringState"')
block = qml[start:start + 1100]
assert 'selected endpoint remains retained' in block
assert 'monitored combined output' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Overlay monitoring:' in block
print("Overlay live retention contract verified (5 checks)")
