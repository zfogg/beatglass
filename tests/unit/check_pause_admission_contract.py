"""Source contract for click-time pause/resume admission."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "pausePlayback"')
    source = QML[start:start + 1200]
    assert 'state === "Playing"' in source
    assert 'state === "Paused"' in source
    assert "resume()" in source and "pause()" in source
    assert "no longer available" in source
    print("pause admission contract: verified")

if __name__ == "__main__":
    main()
