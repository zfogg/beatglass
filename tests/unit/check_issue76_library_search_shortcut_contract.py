"""Verify Ctrl+F focuses and selects the Library filter."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"librarySearchShortcut\"", "sequence: \"Ctrl+F\"", "search.forceActiveFocus()", "search.selectAll()"):
        assert marker in QML, marker
    print("Issue #76 Library search shortcut contract verified (4 checks)")
if __name__ == "__main__": main()
