"""Contract checks for returning from recursive Library results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function returnFromRecursiveResults")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "window.recursiveCatalogActive = false" in block
    assert "recursiveResultsView.currentIndex = -1" in block
    assert 'search.text = ""' in block
    assert "resetLibraryBrowserSelection" in block
    assert "window.returnFromRecursiveResults()" in QML
if __name__ == "__main__":
    main()
