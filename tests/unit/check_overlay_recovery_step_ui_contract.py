from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index('objectName: "overlayRecoveryStep"')
end = qml.index('objectName: "overlayGeometryStatus"', start)
block = qml[start:end]

assert "window.overlayDisplayRecoveryPending" in block
assert "Review settings" in block
assert "Reconnect a display" in block
assert "Retry overlay" in block
print("overlay recovery step UI contract: ok")
