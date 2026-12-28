from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionStatus"')
block = qml[start:start + 1000]
assert 'Accessible.value: text + "; settings revision " + window.overlaySettingsRevision' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Overlay settings retained' in block
assert 'overlaySettingsRevision' in block
print("Overlay retention revision contract verified (5 checks)")
