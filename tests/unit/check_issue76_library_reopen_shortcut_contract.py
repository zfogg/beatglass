"""Contract checks that reopen shortcut uses the shared playback lifecycle."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index("function reopenLibrarySelectionFromShortcut")
    block = QML[start:QML.index("function browserEmptyMessage", start)]
    assert "reopenSelectedLibraryTrack()" in block
    assert "reopenSelectedPlayback.forceActiveFocus()" in block
    assert "window.reopenLibrarySelectionFromShortcut()" in QML
if __name__ == "__main__":
    main()
