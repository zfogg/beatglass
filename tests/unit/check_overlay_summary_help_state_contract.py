from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayShortcutHelp"')
block = qml[start:start + 1200]
assert 'summary review available' in qml
assert 'Accessible.role: Accessible.Status' in block
assert 'Keyboard:' in block
assert 'overlayShortcutHelp' in block
assert 'summary review available' in qml
print("Overlay summary help state contract verified (5 checks)")
