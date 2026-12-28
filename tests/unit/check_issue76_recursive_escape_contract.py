"""Verify Escape returns from recursive results to the folder browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("id: recursiveResultsView", "Keys.onEscapePressed", "window.recursiveCatalogActive = false", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 recursive Escape contract verified (4 checks)")
if __name__ == "__main__": main()
