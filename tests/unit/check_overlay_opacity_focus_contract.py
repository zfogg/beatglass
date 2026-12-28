from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayOpacity"')
block = qml[start:start + 1500]
assert 'window.overlayBridge.setOpacity(value)' in block
assert 'onPressedChanged: if (!pressed) overlayInteractionMode.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Slider' in block
assert 'Adjust the overlay window opacity' in block
assert 'overlaySettingsRevision' in block
print("Overlay opacity focus contract verified (5 checks)")
