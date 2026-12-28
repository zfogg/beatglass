"""Contract checks that choosing a folder resets the shared browser state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("id: folderPicker")
    block = QML[start:QML.index("onRejected:", start)]
    assert "window.resetLibraryBrowserSelection" in block
    assert "window.recursiveCatalogActive = false" in block
    assert "window.recursiveCatalogRows = []" in block
    assert "search.text = \"\"" in block
if __name__ == "__main__":
    main()
