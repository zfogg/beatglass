from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert 'objectName: "overlayActions"' in qml
assert 'settings retained; revision' in qml
assert 'window.overlaySettingsRevision' in qml
assert 'Accessible.role: Accessible.Grouping' in qml
assert 'window.overlayHiddenByUser' in qml
print("Overlay available value contract verified (5 checks)")
