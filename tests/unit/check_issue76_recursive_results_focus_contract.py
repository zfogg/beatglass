"""Verify the recursive results focus shortcut."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "libraryRecursiveResultsFocusShortcut"' in QML
    assert 'sequence: "Ctrl+Alt+Shift+R"' in QML
    assert 'recursiveResultsView.forceActiveFocus()' in QML
    print("Issue #76 recursive results focus contract verified")
if __name__ == "__main__": main()
