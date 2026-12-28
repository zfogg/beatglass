from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayShortcutHelp"')
block = qml[start:start + 1200]
assert 'Ctrl+Alt+Shift+S reviews retained settings' in block
assert 'retained-settings review shortcut available' in block
assert 'reviewing retained overlay settings' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Keyboard:' in block
print("Overlay shortcut capability contract verified (5 checks)")
