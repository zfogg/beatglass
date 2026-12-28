from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsRetentionReviewAction"')
block = qml[start:start + 1100]
assert 'Review recovery settings' in block
assert 'Review retained settings' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'pending-recovery guidance' not in block
assert 'Accessible.role: Accessible.Button' in block
print("Overlay dynamic review contract verified (5 checks)")
