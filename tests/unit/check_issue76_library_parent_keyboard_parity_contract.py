"""Contract checks that Ctrl+Alt+Up matches parent-folder button behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "libraryParentFolderShortcut"')
    block = QML[start:QML.index('objectName: "librarySortShortcut"', start)]
    assert "window.browseFolder = files.parentFolder" in block
    assert "window.resetLibraryBrowserSelection" in block
    assert "window.recursiveCatalogActive = false" in block
if __name__ == "__main__":
    main()
