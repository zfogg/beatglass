from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
for control in ("seekBackPlayback", "seekForwardPlayback", "seekToFrame"):
    if f'target: {control}; property: "enabled"' not in qml:
        raise SystemExit(f"Missing selected-source seek guard for {control}")
print("playback seek selection contract verified")
