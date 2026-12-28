"""Verify the recursive results return shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "libraryRecursiveReturnShortcut"' in QML
    assert 'sequence: "Ctrl+Alt+Shift+B"' in QML
    assert 'onActivated: { window.recursiveCatalogActive = false' in QML
    print("Issue #76 recursive return shortcut contract verified")
if __name__ == "__main__": main()
