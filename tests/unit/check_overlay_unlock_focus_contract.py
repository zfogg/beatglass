from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "unlockOverlay"')
block = qml[start:start + 1000]
assert 'window.unlockOverlayAndRestoreFocus()' in block
assert 'overlayInteractionMode.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Restore keyboard and pointer access' in block
assert 'click-through' in block
print("Overlay unlock focus contract verified (5 checks)")
