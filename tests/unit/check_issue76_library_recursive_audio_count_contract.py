"""Contract checks that recursive analysis is gated by audio results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    assert "recursiveAudioResultCount" in QML
    start = QML.index('objectName: "analyzeRecursiveResults"')
    block = QML[start:QML.index('objectName: "returnToFolderBrowser"', start)]
    assert "window.recursiveAudioResultCount > 0" in block
    assert 'Accessible.value: enabled ? "available; " + window.recursiveAudioResultCount' in block
if __name__ == "__main__":
    main()
