"""Verify recursive focus shortcut returns navigation to Library."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'navigation.currentIndex = 0; recursiveResultsView.forceActiveFocus()' in QML
    print("Issue #76 recursive focus navigation contract verified")
if __name__ == "__main__": main()
