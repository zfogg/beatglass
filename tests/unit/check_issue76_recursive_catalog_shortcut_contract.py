"""Verify Ctrl+Alt+R starts the recursive Library catalog."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "libraryRecursiveCatalogShortcut"' in QML
    assert 'sequence: "Ctrl+Alt+R"' in QML
    assert 'id: addFolderRecursively' in QML
    assert ('onActivated: addFolderRecursively.click()' in QML
            or ('onActivated: window.requestLibraryRecursiveCatalog()' in QML and 'addFolderRecursively.click()' in QML))
    print("Issue #76 recursive catalog shortcut contract verified")
if __name__ == "__main__": main()
