"""Verify playback QML consumes the bridge's single changed signal."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index("target: window.playbackBridge")
block = qml[start: qml.index("target: window.endpointSelectionBridge", start)]
if "function onChanged()" not in block:
    raise SystemExit("playback bridge connection must consume changed()")
for invalid in ("function onSourceChanged()", "function onEpochChanged()", "function onStateChanged()"):
    if invalid in block:
        raise SystemExit(f"playback bridge registers invalid signal handler: {invalid}")
print("playback bridge signal contract verified")
