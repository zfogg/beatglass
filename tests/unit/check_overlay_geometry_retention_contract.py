from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayGeometryStatus"')
block = qml[start:start + 1200]
assert 'settings are retained' in block
assert 'Recovery is pending' in block
assert 'control-window fallback remains active' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Persisted overlay position and size' in block
print("Overlay geometry retention contract verified (5 checks)")
