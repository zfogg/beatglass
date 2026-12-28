"""Verify direct display/size/opacity edits advance the coherent settings revision."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    "window.overlaySettingsRevision += 1",
    "window.overlayBridge.setOpacity(value)",
    "window.overlayBridge.resizeOverlay(sizes[currentIndex][0], sizes[currentIndex][1])",
    "DJ overlay display selection persisted for ",
    "objectName: \"overlayOpacity\"",
    "objectName: \"overlaySize\"",
    "objectName: \"overlayDisplay\"",
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing settings edit revision markers: " + ", ".join(missing))
if qml.count("window.overlaySettingsRevision += 1") < 2:
    raise SystemExit("native synchronization and direct opacity edits must advance settings revision")
print(f"Overlay settings edit revision contract verified ({len(required)} checks)")
