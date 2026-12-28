"""Verify availability recovery does not claim success when settings sync fails."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
for marker in ("const synced = window.syncOverlaySettingsFromBridge()", "if (synced)", "window.overlayLaunchFallbackActive = true"):
    if marker not in qml:
        raise SystemExit(f"Missing availability sync marker: {marker}")
print("Overlay availability sync contract verified (3 checks)")
