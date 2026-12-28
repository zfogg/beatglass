from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function hideOverlayAndRestoreControls()")
end = qml.index("    function quitApplication()", start)
block = qml[start:end]

failure = block.index("if (!hidden)")
after_failure = block[failure:]
assert "window.overlayLaunchFallbackActive = true" in after_failure
assert "window.overlayDisplayRecoveryPending = true" in after_failure
print("overlay hide failure pending contract: ok")
