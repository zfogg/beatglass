from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function restoreOverlayDisplaySelectionFromBridge()")
end = qml.index("    function restoreOverlayVisualStateFromBridge()", start)
block = qml[start:end]

assert "if (!window.overlayBridge)" in block
assert "window.overlayDisplaySelectionRequired = true" in block
assert "window.overlayLaunchFallbackActive = true" in block
print("overlay selection bridge fallback contract: ok")
