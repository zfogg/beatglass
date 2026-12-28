"""Verify stop shortcut uses a shared recovery path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function stopPlaybackWithRecovery(message)", "window.stopPlaybackWithRecovery(\"Playback stopped from keyboard shortcut", "window.playbackBridge.stop()"):
        assert marker in QML, marker
    print("Issue #76 stop shortcut contract verified (3 checks)")
if __name__ == "__main__": main()
