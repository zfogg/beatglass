"""Verify recursive results expose their count accessibly."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Accessible.value: window.recursiveCatalogRows.length + " results"' in QML
    print("Issue #76 recursive results count accessibility contract verified")
if __name__ == "__main__": main()
