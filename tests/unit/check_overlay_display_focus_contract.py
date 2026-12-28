from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayDisplay"')
block = qml[start:start + 1400]
assert 'window.persistOverlayDisplaySelection(currentIndex, currentText)' in block
assert 'overlayDisplayStatus.forceActiveFocus()' in block
assert 'forceActiveFocus()' in block
assert 'Accessible.role: Accessible.ComboBox' in block
assert 'current display' in block.lower()
print("Overlay display focus contract verified (5 checks)")
