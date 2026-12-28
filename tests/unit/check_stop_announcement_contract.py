"""Source contract for successful stop announcement."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "stopPlayback"')
    source = QML[start:start + 1100]
    assert "window.playbackBridge.stop()" in source
    assert "Playback stopped; the source is ready to reopen" in source
    assert "already stopped" in source
    print("stop announcement contract: verified")

if __name__ == "__main__":
    main()
