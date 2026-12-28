from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummary"')
block = qml[start:start + 1600]
assert 'activeFocusOnTab: true' in block
assert 'settings revision' in block
assert 'recovery pending' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Current overlay display, size, opacity' in block
print("Overlay summary focus contract verified (5 checks)")
