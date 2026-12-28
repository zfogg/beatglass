"""Contract checks for the Library clear-selection shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "libraryClearShortcut"')
    block = QML[start:QML.index('objectName: "libraryCatalogStatusFocusShortcut"', start)]
    assert "window.resetLibraryBrowserSelection" in block
    assert "selectedAudioUrl" in block
if __name__ == "__main__":
    main()
