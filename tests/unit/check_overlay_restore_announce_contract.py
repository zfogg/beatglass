from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "restoreOverlay"')
block = qml[start:start + 1600]
assert 'window.showOverlayAndHideControls()' in block
assert 'DJ overlay restore requested' in block
assert 'persisted display, geometry, and opacity' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Restore the overlay' in block
print("Overlay restore announcement contract verified (5 checks)")
