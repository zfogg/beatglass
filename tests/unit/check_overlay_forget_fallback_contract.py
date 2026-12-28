"""Verify forgetting a saved display activates fallback state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'window.overlaySettingsRevision += 1\n        window.overlayLaunchFallbackActive = true\n        window.overlayDisplaySelectionRequired = true'
if marker not in qml:
    raise SystemExit("Missing forget-display fallback state")
print("Overlay forget fallback contract verified (1 check)")
