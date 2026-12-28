"""Verify the click-through control handles native setter failures."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("const applied = window.overlayBridge.setClickThrough(requestedClickThrough)", "if (!applied || checked !== requestedClickThrough)"):
    if marker not in qml:
        raise SystemExit(f"Missing click-through result marker: {marker}")
print("Overlay click-through result contract verified (2 checks)")
