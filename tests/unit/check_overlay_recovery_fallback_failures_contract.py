from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index("    function recoverOverlayAfterDisplayChange()")
end = qml.index("    function forgetUnavailableOverlayDisplay()", start)
block = qml[start:end]

assert block.count("window.overlayLaunchFallbackActive = true") == 4
print("overlay recovery fallback failure contract: ok")
