from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
assert qml.count("overlay settings are retained") >= 3
assert "DJ overlay unavailable; control window remains available" in qml
assert "DJ overlay visual state unavailable; control window remains available" in qml
assert "DJ overlay could not be restored; control window remains available" in qml
assert "tray/taskbar fallback" in qml
print("Overlay fallback detail contract verified (5 checks)")
