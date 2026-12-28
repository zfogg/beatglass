from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "overlayInteractionMode"')
block = qml[start:start + 800]
assert 'recovery pending; settings retained' in block
assert 'Recovery is pending; overlay settings are retained.' in block
assert 'Accessible.role: Accessible.StaticText' in block
assert 'Input mode' in block
assert 'Current overlay pointer interaction mode' in block
print("Overlay interaction retention contract verified (5 checks)")
