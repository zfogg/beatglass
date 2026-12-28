from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function showOverlayAndHideControls()")
end = qml.index("    function unlockOverlayAndRestoreFocus()", start)
block = qml[start:end]

assert "window.restoreOverlayVisualStateFromBridge()" in block
assert "window.overlayLaunchFallbackActive = true" in block
assert "DJ overlay visual state unavailable; control window remains available" in block
print("overlay show visual failure fallback contract: ok")
