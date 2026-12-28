from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert 'objectName: "overlayActions"' in qml
assert 'unavailable; control-window fallback active; settings retained' in qml
assert 'Accessible.role: Accessible.Grouping' in qml
assert 'settings retained' in qml
assert 'window.overlayBridge && window.overlayBridge.available' in qml
print("Overlay fallback value contract verified (5 checks)")
