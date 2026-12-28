"""Verify reapply settings failures retain explicit fallback state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "function reapplyOverlaySettingsAndRestore()",
    "window.overlayDisplayRecoveryPending = true",
    "window.overlayBridge.moveToScreen(window.overlayBridge.screenIndex)",
    "window.restoreOverlayVisualStateFromBridge()",
    "Persisted overlay settings unavailable; control window remains available as the tray/taskbar fallback.",
    "Persisted overlay display, geometry, and opacity reapplied.",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay reapply fallback markers: " + ", ".join(missing))
print(f"Overlay reapply fallback contract verified ({len(required)} checks)")
