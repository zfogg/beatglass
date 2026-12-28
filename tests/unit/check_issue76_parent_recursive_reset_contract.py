"""Verify parent navigation closes stale recursive results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'window.recursiveCatalogActive = false\n                            window.recursiveCatalogRows = []' in QML
    print("Issue #76 parent recursive reset contract verified")
if __name__ == "__main__": main()
