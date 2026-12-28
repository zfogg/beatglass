"""Contract checks for the shared Library browser selection reset workflow."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function resetLibraryBrowserSelection")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "window.clearSelectedAudio()" in block
    assert "browser.currentIndex = -1" in block
    assert "announceVisualizationRecovery(message)" in block
    assert "browser.forceActiveFocus()" in block
    refresh = QML[QML.index('objectName: "refreshFolder"'):QML.index('objectName: "folderPath"')]
    assert "window.resetLibraryBrowserSelection" in refresh
if __name__ == "__main__":
    main()
