from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "reapplyOverlaySettings"')
block = qml[start:start + 1300]
assert 'window.reapplyOverlaySettingsAndRestore()' in block
assert 'overlayDisplayStatus.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Reapply the saved display' in block
assert 'Current overlay display' in qml
print("Overlay reapply focus contract verified (5 checks)")
