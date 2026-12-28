from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlaySummaryReviewShortcut"')
block = qml[start:start + 800]
assert 'settings revision " + window.overlaySettingsRevision' in block
assert 'window.overlayDisplayRecoveryPending' in block
assert 'overlaySummaryReviewShortcut' in block
assert 'navigation.currentIndex = 1' in block
assert 'Qt.ApplicationShortcut' in block
print("Overlay summary shortcut revision contract verified (5 checks)")
