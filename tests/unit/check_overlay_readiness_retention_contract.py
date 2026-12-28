from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayDataReadiness"')
block = qml[start:start + 1100]
assert 'accepted snapshot remains retained' in block
assert 'last accepted snapshot remains retained' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Overlay estimates: accepted snapshot ready' in block
print("Overlay readiness retention contract verified (5 checks)")
