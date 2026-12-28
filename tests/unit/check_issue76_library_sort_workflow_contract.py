"""Contract checks for shared Library sort action behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function toggleLibrarySort")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "sortDescending" in block
    assert "announceVisualizationRecovery" in block
    assert "target.forceActiveFocus()" in block
    assert "window.toggleLibrarySort(sortOrder)" in QML
if __name__ == "__main__":
    main()
