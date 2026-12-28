from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("        function onAvailableChanged()")
end = qml.index("    Component.onCompleted:", start)
block = qml[start:end]

hide = block.index("window.hideOverlayAndRestoreControls()")
after_hide = block[hide:]
assert "window.overlayDisplayRecoveryPending = true" in after_hide
assert "window.overlayDisplaySelectionRequired = true" in after_hide
print("overlay availability-loss pending contract: ok")
