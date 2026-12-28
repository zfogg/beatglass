from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySettingsSummaryReviewAction"')
block = qml[start:start + 1200]
assert 'current settings revision " + window.overlaySettingsRevision' in block
assert 'Focus the consolidated overlay settings summary' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Accessible.description' in block
assert 'recovery state' in block
print("Overlay summary action description contract verified (5 checks)")
