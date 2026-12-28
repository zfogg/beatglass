from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function syncOverlaySettingsStateFromBridge()")
end = qml.index("    function syncOverlaySettingsFromBridge()", start)
block = qml[start:end]

assert "!isFinite(opacity) || opacity < 0.2 || opacity > 1.0 || !geometryReady" in block
assert "window.overlayLaunchFallbackActive = true" in block
assert "window.overlayDisplayRecoveryPending = true" in block
print("overlay invalid settings fallback contract: ok")
