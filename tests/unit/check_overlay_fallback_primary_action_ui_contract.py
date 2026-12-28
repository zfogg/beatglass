from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index('objectName: "overlayFallbackReviewAction"')
end = qml.index('objectName: "overlayGeometryStatus"', start)
block = qml[start:end]

assert "window.overlayLaunchFallbackActive || window.overlayDisplayRecoveryPending" in block
assert "Review recovery" in block
assert "overlaySettingsSummary.forceActiveFocus()" in block
assert "Overlay recovery workflow focused" in block
print("overlay fallback primary action UI contract: ok")
