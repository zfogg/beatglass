"""Verify double-clicking folders opens them and audio files plays them."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'onDoubleClicked: { browser.currentIndex = index; window.activateEntry(index); if (!fileIsDir) playSelectedTrack.click() }' in QML
    print("Issue #76 folder double-click contract verified")
if __name__ == "__main__": main()
