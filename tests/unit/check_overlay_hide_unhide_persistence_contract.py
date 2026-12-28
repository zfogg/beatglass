"""Verify explicit hide/unhide state is discoverable and resets on quit."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "property bool overlayHiddenByUser: false",
    "window.overlayHiddenByUser = true",
    "window.overlayHiddenByUser = false",
    "hidden by user",
    "function hideOverlayAndRestoreControls()",
    "function showOverlayAndHideControls()",
    "function quitApplication()",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing hide/unhide persistence markers: " + ", ".join(missing))
print(f"Overlay hide/unhide persistence contract verified ({len(required)} checks)")
