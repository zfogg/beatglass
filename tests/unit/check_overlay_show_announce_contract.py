from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "showOverlay"')
block = qml[start:start + 1500]
assert 'window.showOverlayAndHideControls()' in block
assert 'DJ overlay launch requested' in block
assert 'persisted settings' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'selected display' in block
print("Overlay show announcement contract verified (5 checks)")
