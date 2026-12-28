from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummaryReviewAction"')
block = qml[start:start + 900]
assert 'Review overlay summary' in block
assert 'overlaySettingsSummary.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'display, size, opacity, and recovery state' in block
assert 'activeFocusOnTab: true' in block
print("Overlay summary review contract verified (5 checks)")
