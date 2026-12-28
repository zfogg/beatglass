from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function syncOverlaySettingsStateFromBridge()")
end = qml.index("    function syncOverlaySettingsFromBridge()", start)
block = qml[start:end]

assert "if (!window.overlayBridge)" in block
assert "window.overlayLaunchFallbackActive = true" in block
assert "window.overlayDisplayRecoveryPending = true" in block
print("overlay settings-state bridge fallback contract: ok")
