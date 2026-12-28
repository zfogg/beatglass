from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function unlockOverlayAndRestoreFocus()")
end = qml.index("    function reapplyOverlaySettingsAndRestore()", start)
block = qml[start:end]

assert "window.overlayLaunchFallbackActive = true" in block
assert "window.overlayDisplayRecoveryPending = true" in block
assert "control-window fallback remains available" in block
print("overlay unlock failure pending contract: ok")
