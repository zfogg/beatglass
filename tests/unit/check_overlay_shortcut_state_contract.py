from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayShortcutHelp"')
block = qml[start:start + 1700]
assert 'retained-settings review shortcut available' in block
assert 'retained-settings review unavailable' in block
assert 'window.overlayBridge !== null' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Ctrl+Alt+Shift+S reviews retained settings' in block
print("Overlay shortcut state contract verified (5 checks)")
