from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert "native overlay launch fallback is active" in qml
assert "control window remains available" in qml
assert "overlay settings are retained" in qml
assert 'Accessible.role: Accessible.Grouping' in qml
assert 'objectName: "overlayActions"' in qml
print("Overlay fallback status contract verified (5 checks)")
