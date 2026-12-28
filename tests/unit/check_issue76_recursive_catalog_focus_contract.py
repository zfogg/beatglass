"""Verify recursive catalog discovery focuses its result list."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert "browseRecursive(window.browseFolder, search.text)" in QML
    assert "recursiveResultsView.forceActiveFocus()" in QML
    print("Issue #76 recursive catalog focus contract verified (2 checks)")
if __name__ == "__main__": main()
