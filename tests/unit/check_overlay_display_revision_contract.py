"""Verify successful display selection advances the settings revision."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlayPreferredDisplayName = name\n        window.overlaySettingsRevision += 1'
if marker not in qml:
    raise SystemExit("Missing overlay display settings revision update")
print("Overlay display revision contract verified (1 check)")
