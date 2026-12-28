"""Contract checks for the Library browser Escape reset workflow."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function clearLibrarySelectionAndFilter")
    block = QML[start:QML.index("function focusLibraryFilter", start)]
    assert "window.clearSelectedAudio()" in block
    assert 'search.text = ""' in block
    assert "browser.currentIndex = -1" in block
    assert "target.forceActiveFocus()" in block
    assert "window.clearLibrarySelectionAndFilter(search)" in QML
if __name__ == "__main__":
    main()
