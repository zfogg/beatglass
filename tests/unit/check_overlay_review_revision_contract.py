from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionReviewAction"')
block = qml[start:start + 1600]
assert 'settings revision " + window.overlaySettingsRevision' in block
assert 'Reviewing retained overlay settings while recovery is pending' in block
assert 'native overlay recovery is available at settings revision' in block
assert 'window.announceCaptureRecoveryState' in block
assert 'Accessible.role: Accessible.Button' in block
print("Overlay review revision contract verified (5 checks)")
