"""Contract checks for shared Library filter clearing behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function clearLibraryFilter")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert 'search.text = ""' in block
    assert "target.forceActiveFocus()" in block
    assert "Library filter cleared" in block
    assert "window.clearLibraryFilter(browser)" in QML
if __name__ == "__main__":
    main()
