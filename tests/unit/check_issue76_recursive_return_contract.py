"""Verify recursive results provide a return-to-browser action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"returnToFolderBrowser\"", "window.recursiveCatalogActive = false", "Returned to the current folder browser.", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 recursive return contract verified (4 checks)")
if __name__ == "__main__": main()
