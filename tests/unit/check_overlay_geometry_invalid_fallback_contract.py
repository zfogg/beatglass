from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function syncOverlayGeometryStateFromBridge()")
end = qml.index("    function syncOverlaySettingsStateFromBridge()", start)
block = qml[start:end]

assert "window.overlayBridge.geometry.width <= 0" in block
assert "window.overlayLaunchFallbackActive = true" in block
assert "window.overlayDisplayRecoveryPending = true" in block
print("overlay invalid geometry fallback contract: ok")
