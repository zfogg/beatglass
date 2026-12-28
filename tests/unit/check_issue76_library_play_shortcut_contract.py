"""Contract checks that play shortcut uses shared playback behavior."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function playLibrarySelectionFromShortcut")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "playSelectedLibraryTrack()" in block
    assert "playSelectedTrack.forceActiveFocus()" in block
    assert "window.playLibrarySelectionFromShortcut()" in QML
if __name__ == "__main__":
    main()
