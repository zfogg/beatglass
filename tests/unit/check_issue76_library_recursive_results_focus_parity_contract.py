"""Contract checks for the dedicated recursive-results focus shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "libraryRecursiveResultsFocusShortcut"')
    block = QML[start:start + 300]
    assert "window.recursiveCatalogActive" in block
    assert "window.focusLibraryResults()" in block
if __name__ == "__main__":
    main()
