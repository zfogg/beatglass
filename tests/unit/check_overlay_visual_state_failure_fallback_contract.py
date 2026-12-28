from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function restoreOverlayVisualStateFromBridge()")
end = qml.index("    function syncOverlaySizePreferenceFromGeometry", start)
block = qml[start:end]

assert block.count("window.overlayLaunchFallbackActive = true") == 5
assert block.count("window.overlayDisplayRecoveryPending = true") == 5
print("overlay visual-state failure fallback contract: ok")
