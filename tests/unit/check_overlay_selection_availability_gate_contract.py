from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function restoreOverlayDisplaySelectionFromBridge()")
end = qml.index("    function restoreOverlayVisualStateFromBridge()", start)
block = qml[start:end]

assert "!window.overlayBridge.available" in block
assert "window.overlayDisplaySelectionRequired = !window.overlayBridge.available" in block
assert "return window.overlayBridge.available && savedIndex >= 0" in block
print("overlay selection availability gate contract: ok")
