"""Verify overlay interaction mode names include recovery readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayInteractionMode"',
    'Accessible.name: "Overlay interaction mode: " + text + (window.overlayDisplayRecoveryPending ? ", recovery pending" : ", ready")',
    'Accessible.value: text + (window.overlayDisplayRecoveryPending ? "; recovery pending; settings retained" : "")',
    '"Input mode: click-through"',
    '"Input mode: interactive"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay interaction name markers: " + ", ".join(missing))
print(f"Overlay interaction name contract verified ({len(required)} checks)")
