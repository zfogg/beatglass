from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionReviewAction"')
block = qml[start:start + 1200]
assert 'settings revision " + window.overlaySettingsRevision' in block
assert 'recovery pending' in block
assert 'settings retained' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Review retained settings' in block
print("Overlay review value revision contract verified (5 checks)")
