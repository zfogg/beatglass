"""Verify reapply shortcut returns focus to its action control."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
block = qml[qml.index('objectName: "overlayReapplyShortcut"'):]
block = block[:block.index('Shortcut {', 1)] if 'Shortcut {' in block[1:] else block
if "reapplyOverlaySettings.forceActiveFocus()" not in block:
    raise SystemExit("Missing reapply shortcut focus restoration")
print("Overlay reapply shortcut focus contract verified (1 check)")
