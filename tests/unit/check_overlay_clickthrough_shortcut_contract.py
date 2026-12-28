"""Verify click-through shortcut delegates unlock to the focus-safe helper."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
marker = 'if (!requested) {\n                window.unlockOverlayAndRestoreFocus()\n                return\n            }'
if marker not in qml:
    raise SystemExit("Missing click-through shortcut unlock handoff")
print("Overlay click-through shortcut contract verified (1 check)")
