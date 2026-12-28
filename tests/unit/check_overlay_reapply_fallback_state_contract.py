"""Verify reapply failures activate overlay fallback state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
block = qml[qml.index('function reapplyOverlaySettingsAndRestore()'):]
block = block[:block.index('function recoverOverlayAfterDisplayChange()')]
if block.count("window.overlayLaunchFallbackActive = true") < 3:
    raise SystemExit("Missing reapply fallback state handling")
print("Overlay reapply fallback state contract verified (1 check)")
