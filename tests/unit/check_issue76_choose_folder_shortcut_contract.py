"""Verify the Library folder chooser keyboard shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "libraryChooseFolderShortcut"' in QML
    assert 'sequence: "Ctrl+Alt+F"' in QML
    assert 'navigation.currentIndex = 0; folderPicker.open()' in QML
    print("Issue #76 choose-folder shortcut contract verified")
if __name__ == "__main__": main()
