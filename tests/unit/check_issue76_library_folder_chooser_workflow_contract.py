"""Contract checks for shared Library folder chooser behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function openLibraryFolderChooser")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "folderPicker.open()" in block
    assert "chooseFolder.forceActiveFocus()" in block
    assert "Choose a Library folder dialog opened" in block
    assert "window.openLibraryFolderChooser()" in QML
if __name__ == "__main__":
    main()
