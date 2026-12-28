from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "clickThrough"')
block = qml[start:start + 1400]
assert 'window.overlayBridge.setClickThrough(requestedClickThrough)' in block
assert 'overlayInteractionMode.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.CheckBox' in block
assert 'could not change input mode' in block
assert 'Toggle pointer click-through' in block
print("Overlay click-through focus contract verified (5 checks)")
