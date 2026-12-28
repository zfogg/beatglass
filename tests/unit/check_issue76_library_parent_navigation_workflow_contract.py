"""Contract checks for shared parent-folder navigation behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function navigateLibraryParentFolder")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "window.browseFolder = files.parentFolder" in block
    assert 'search.text = ""' in block
    assert "recursiveCatalogRows = []" in block
    assert "resetLibraryBrowserSelection" in block
    assert "window.navigateLibraryParentFolder()" in QML
if __name__ == "__main__":
    main()
