from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "hideOverlay"')
block = qml[start:start + 1200]
assert 'window.hideOverlayAndRestoreControls()' in block
assert 'DJ overlay hidden' in block
assert 'control-window fallback restored' in block
assert 'overlay settings retained' in block
assert 'Accessible.role: Accessible.Button' in block
print("Overlay hide announcement contract verified (5 checks)")
