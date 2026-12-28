from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummaryReviewAction"')
block = qml[start:start + 1100]
assert 'Accessible.value: (window.overlayDisplayRecoveryPending ? "recovery pending" : "available") + "; settings revision " + window.overlaySettingsRevision' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'Review overlay summary' in block
assert 'window.overlaySettingsRevision' in block
print("Overlay summary action value contract verified (5 checks)")
