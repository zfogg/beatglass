"""Verify the control window exposes a discoverable restore action after hide."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
docs = (root / "docs/issue-76-visual-implementation-audit.md").read_text(encoding="utf-8")
required = [
    'objectName: "restoreOverlay"',
    'window.overlayHiddenByUser ? "Restore hidden overlay" : "Restore overlay"',
    'window.overlayHiddenByUser ? "hidden by user" : "available"',
    'Restore the overlay hidden by the user',
    'Explicit hide/unhide now tracks user intent separately',
]
missing = [marker for marker in required if marker not in qml + docs]
if missing:
    raise SystemExit("Missing hidden-overlay restore control markers: " + ", ".join(missing))
print(f"Overlay hidden-restore control contract verified ({len(required)} checks)")
