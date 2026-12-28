"""Contract checks for recursive return-action focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function focusLibraryRecursiveReturnAction")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "navigation.currentIndex = 0" in block
    assert "returnToFolderBrowser.forceActiveFocus()" in block
    assert "Library return-to-folder action focused" in block
    assert "window.focusLibraryRecursiveReturnAction()" in QML
if __name__ == "__main__":
    main()
