from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert "recovery is pending" in qml
assert "control-window fallback remains available" in qml
assert "persisted settings are retained" in qml
assert 'objectName: "overlayActions"' in qml
assert 'Accessible.role: Accessible.Grouping' in qml
print("Overlay recovery description contract verified (5 checks)")
