from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayShortcutHelp"')
block = qml[start:start + 1500]
assert 'Ctrl+Alt+Shift+M reviews overlay summary' in block
assert 'reviewing the overlay summary' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Keyboard:' in block
assert 'Ctrl+Alt+Shift+S reviews retained settings' in block
print("Overlay summary help contract verified (5 checks)")
