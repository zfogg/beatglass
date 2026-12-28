from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index('objectName: "overlayFallbackState"')
end = qml.index('objectName: "overlayGeometryStatus"', start)
block = qml[start:end]

assert "window.overlayLaunchFallbackActive || !window.overlayBridge.available" in block
assert "Review persisted settings, then use Restore overlay." in block
assert "Use Retry overlay after reconnecting a display." in block
print("overlay fallback workflow UI contract: ok")
