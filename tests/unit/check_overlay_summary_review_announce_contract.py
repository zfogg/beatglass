from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummaryReviewAction"')
block = qml[start:start + 1200]
assert 'overlaySettingsSummary.forceActiveFocus()' in block
assert 'Overlay summary reviewed; settings revision' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'window.announceCaptureRecoveryState' in block
assert 'Accessible.role: Accessible.Button' in block
print("Overlay summary review announcement contract verified (5 checks)")
