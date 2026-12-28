"""Contract checks that refresh makes its selection-reset behavior explicit."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "refreshFolder"')
    block = QML[start:QML.index('objectName: "folderPath"', start)]
    assert 'Accessible.value: enabled ? "available; clears the current selection"' in block
    assert "window.clearSelectedAudio()" in block
    assert "browser.currentIndex = -1" in block
    assert "refreshCatalog()" in block
if __name__ == "__main__":
    main()
