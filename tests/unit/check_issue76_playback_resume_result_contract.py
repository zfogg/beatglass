"""Verify playback resume announces the bridge result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("const resumed = window.playbackBridge.resume()", "Playback resumed; accepted snapshot retained.", "Playback resume failed; the playback state was unchanged."):
        assert marker in QML, marker
    print("Issue #76 playback resume result contract verified (3 checks)")
if __name__ == "__main__": main()
