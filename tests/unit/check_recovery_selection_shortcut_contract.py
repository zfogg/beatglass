"""Verify a keyboard shortcut focuses persisted recovery selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "persistedRecoveryShortcut"',
    'sequence: "Ctrl+Shift+R"',
    "navigation.currentIndex = 0",
    "persistedRecoveryRuns.forceActiveFocus()",
    "Persisted recovery selector focused; choose a saved run to retry or discard.",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing persisted recovery shortcut markers: " + ", ".join(missing))
print(f"Recovery selection shortcut contract verified ({len(required)} checks)")
