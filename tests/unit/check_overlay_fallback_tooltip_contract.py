from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert "Overlay window actions are unavailable" in qml
assert "control-window fallback is active" in qml
assert "overlay settings are retained" in qml
assert 'objectName: "overlayActions"' in qml
assert 'Accessible.role: Accessible.Grouping' in qml
print("Overlay fallback tooltip contract verified (5 checks)")
