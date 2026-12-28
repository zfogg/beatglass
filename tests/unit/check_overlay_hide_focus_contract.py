from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "hideOverlay"')
block = qml[start:start + 900]
assert 'window.hideOverlayAndRestoreControls()' in block
assert 'restoreOverlay.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'restore the control window' in block
assert 'Hide the DJ overlay' in block
print("Overlay hide focus contract verified (5 checks)")
