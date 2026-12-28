from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

readme = Path("README.md").read_text(encoding="utf-8")
states = Path("design/v1/STATES.md").read_text(encoding="utf-8")
qml = read_desktop_qml()
for theme in ("Light", "Dark", "High contrast", "Purple", "Blue", "Yellow"):
    assert theme in readme
    assert theme in qml
assert "reduced-motion preference" in readme
assert "Light, Dark, High contrast, Purple, Blue, Yellow" in states
assert 'property var themeNames: ["Light", "Dark", "High contrast", "Purple", "Blue", "Yellow"]' in qml
print("README/theme status contract verified (9 checks)")