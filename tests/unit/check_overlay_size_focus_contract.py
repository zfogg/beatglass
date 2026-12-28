from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySize"')
block = qml[start:start + 1800]
assert 'window.overlayBridge.resizeOverlay' in block
assert 'overlayGeometryStatus.forceActiveFocus()' in block
assert 'window.announceCaptureRecoveryState' in block
assert 'Accessible.role: Accessible.ComboBox' in block
assert 'window.overlayPreferredSizeIndex' in block
print("Overlay size focus contract verified (5 checks)")
