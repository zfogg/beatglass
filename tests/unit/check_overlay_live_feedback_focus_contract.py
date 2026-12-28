from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


QML = read_desktop_qml()
start = QML.index('objectName: "overlayMonitoringAction"')
end = QML.index('objectName: "overlayCaptureRecoveryAction"', start)
block = QML[start:end]

assert 'overlayLiveMonitoringState' in block
assert 'forceActiveFocus()' in block
assert 'window.announceCaptureRecoveryState' in block

label_start = QML.index('objectName: "overlayLiveMonitoringState"')
label_end = QML.index('objectName: "overlayMonitoringAction"', label_start)
label = QML[label_start:label_end]
assert 'activeFocusOnTab: true' in label
assert 'Accessible.role: Accessible.Status' in label

print("Overlay live feedback focus contract verified (5 checks)")
