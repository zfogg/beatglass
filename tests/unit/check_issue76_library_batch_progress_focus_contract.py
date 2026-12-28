"""Contract checks for Library batch progress focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function focusLibraryBatchProgress")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "navigation.currentIndex = 0" in block
    assert "analysisBatchProgressBar.forceActiveFocus()" in block
    assert "Library analysis batch progress focused" in block
    assert "window.focusLibraryBatchProgress()" in QML
if __name__ == "__main__":
    main()
