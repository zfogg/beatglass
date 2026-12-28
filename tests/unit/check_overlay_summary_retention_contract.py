from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummary"')
block = qml[start:start + 1600]
assert 'recovery pending · settings retained' in block
assert 'launch fallback active' in block
assert 'settings retained' in block
assert 'whether persisted settings are retained' in block
assert 'Accessible.role: Accessible.Status' in block
print("Overlay summary retention contract verified (5 checks)")
