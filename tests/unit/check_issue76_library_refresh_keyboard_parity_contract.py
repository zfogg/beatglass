"""Contract checks that keyboard refresh shares the browser reset path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "libraryRefreshShortcut"')
    block = QML[start:QML.index('objectName: "libraryParentFolderShortcut"', start)]
    assert "files.refresh()" in block
    assert "window.refreshCatalog()" in block
    assert "window.resetLibraryBrowserSelection" in block
if __name__ == "__main__":
    main()
