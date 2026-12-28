"""Verify the results shortcut focuses the active Library result list."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"libraryResultsShortcut\"", "sequence: \"Ctrl+Alt+Shift+L\"", "window.recursiveCatalogActive", "recursiveResultsView.forceActiveFocus()", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 Library results shortcut contract verified (5 checks)")
if __name__ == "__main__": main()
