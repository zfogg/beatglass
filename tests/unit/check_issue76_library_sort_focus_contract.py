"""Contract checks for Library sort-control focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function focusLibrarySortControl")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "navigation.currentIndex = 0" in block
    assert "sortOrder.forceActiveFocus()" in block
    assert "Library sort control focused" in block
    assert "window.focusLibrarySortControl()" in QML
if __name__ == "__main__":
    main()
