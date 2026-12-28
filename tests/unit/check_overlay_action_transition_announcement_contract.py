"""Verify bridge/display transitions announce action enablement changes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function onAvailableChanged()",
    "Overlay actions disabled; control-window fallback remains available until the native overlay recovers.",
    "Overlay actions restored; native display settings are available.",
    "overlay actions disabled and controls restored until a display is available.",
    "choose a display to re-enable overlay actions and resume monitoring.",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay action transition announcement markers: " + ", ".join(missing))
print(f"Overlay action transition announcement contract verified ({len(required)} checks)")
