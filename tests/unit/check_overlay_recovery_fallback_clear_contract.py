"""Verify successful display recovery clears fallback-active state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlaySettingsRevision += 1\n        window.overlayLaunchFallbackActive = false\n        window.overlayDisplaySelectionRequired = false'
if marker not in qml:
    raise SystemExit("Missing recovery fallback clear")
print("Overlay recovery fallback clear contract verified (1 check)")
