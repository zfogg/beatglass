from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummaryReviewAction"')
end = qml.index('objectName: "overlayPersistedRecoveryDiagnostic"', start)
block = qml[start:end]

assert 'text: window.overlayLaunchFallbackActive ? "Review recovery" : "Review overlay summary"' in block
assert "Overlay recovery reviewed" in block
assert "overlaySettingsSummary.forceActiveFocus()" in block
print("overlay recovery review action UI contract: ok")
