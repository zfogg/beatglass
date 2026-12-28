from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function restoreOverlayFallbackControls(reason)")
end = qml.index("    function showOverlayAndHideControls()", start)
block = qml[start:end]

assert "window.overlayLaunchFallbackActive = true" in block
assert "window.overlayDisplayRecoveryPending = true" in block
assert "window.show()" in block
print("overlay fallback controls pending contract: ok")
