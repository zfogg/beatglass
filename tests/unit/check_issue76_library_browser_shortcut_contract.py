"""Verify Ctrl+Alt+L focuses the Library browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"libraryBrowserShortcut\"", "sequence: \"Ctrl+Alt+L\"", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 Library browser shortcut contract verified (3 checks)")
if __name__ == "__main__": main()
