from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayShortcutHelp"')
block = qml[start:start + 1200]
assert 'Ctrl+Alt+Shift+S reviews retained settings' in block
assert 'reviewing retained overlay settings' in block
assert 'Accessible.role: Accessible.Status' in block
assert 'Overlay keyboard shortcuts' in block
assert 'Ctrl+Alt+Shift+P focuses reapply' in block
print("Overlay shortcut help contract verified (5 checks)")
