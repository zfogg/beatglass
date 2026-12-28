"""Verify startup enters fallback when native settings sync fails."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'const synced = window.syncOverlaySettingsFromBridge()\n            if (!synced)'
if marker not in qml:
    raise SystemExit("Missing startup sync result handling")
print("Overlay startup sync result contract verified (1 check)")
