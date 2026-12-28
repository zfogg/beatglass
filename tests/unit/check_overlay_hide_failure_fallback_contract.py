from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function hideOverlayAndRestoreControls()")
end = qml.index("    function quitApplication()", start)
block = qml[start:end]

assert "const hidden = !window.overlayBridge || window.overlayBridge.hideOverlay()" in block
assert "if (!hidden)" in block
assert "window.overlayLaunchFallbackActive = true" in block
assert "control-window fallback remains active." in block
print("overlay hide failure fallback contract: ok")
