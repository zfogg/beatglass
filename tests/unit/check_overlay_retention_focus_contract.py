from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionStatus"')
block = qml[start:start + 1300]
assert 'activeFocusOnTab: true' in block
assert 'Persisted settings remain available' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Overlay settings retained while recovery is pending' in block
assert 'overlaySettingsRetentionStatus' in block
print("Overlay retention focus contract verified (5 checks)")
