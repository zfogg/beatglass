"""Contract checks for the Library filter focus shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function focusLibraryFilter")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "search.forceActiveFocus()" in block
    assert "search.selectAll()" in block
    assert "Library filter focused" in block
    assert "window.focusLibraryFilter()" in QML
    assert 'window.focusLibraryFilter("Library filter focused; type to filter the current folder.")' in QML
if __name__ == "__main__":
    main()
