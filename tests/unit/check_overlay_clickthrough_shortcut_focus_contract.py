"""Verify click-through shortcut returns focus to its control."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
block = qml[qml.index('objectName: "overlayClickThroughShortcut"'):]
block = block[:block.index('Shortcut {', 1)] if 'Shortcut {' in block[1:] else block
if block.count("clickThroughToggle.forceActiveFocus()") < 2:
    raise SystemExit("Missing click-through shortcut focus restoration")
print("Overlay click-through shortcut focus contract verified (1 check)")
