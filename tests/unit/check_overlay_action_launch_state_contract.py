"""Verify overlay actions expose launch fallback and hidden-user state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayActions"',
    'window.overlayHiddenByUser ? "available; hidden by user"',
    'window.overlayLaunchFallbackActive',
    'native overlay launch fallback is active',
    'Overlay actions are available; hidden by user',
    'control-window fallback is active',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay action launch-state markers: " + ", ".join(missing))
print(f"Overlay action launch-state contract verified ({len(required)} checks)")
