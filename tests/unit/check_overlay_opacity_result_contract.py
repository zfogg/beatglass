"""Verify opacity bridge failures roll the QML slider back safely."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("const applied = window.overlayBridge.setOpacity(value)", "if (!applied)", "value = window.overlayBridge.opacity"):
    if marker not in qml:
        raise SystemExit(f"Missing opacity rollback marker: {marker}")
print("Overlay opacity result contract verified (3 checks)")
