from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionReviewAction"')
block = qml[start:start + 1500]
assert 'ToolTip.text: Accessible.description + " Current settings revision: " + window.overlaySettingsRevision' in block
assert 'Accessible.description' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'window.overlaySettingsRevision' in block
assert 'Review retained settings' in block
print("Overlay review tooltip contract verified (5 checks)")
