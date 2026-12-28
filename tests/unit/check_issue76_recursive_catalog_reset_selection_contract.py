"""Verify recursive cataloging clears the selected audio source."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'onClicked: {\n                            window.clearSelectedAudio()\n                            window.recursiveCatalogRows' in QML
    print("Issue #76 recursive catalog selection reset contract verified")
if __name__ == "__main__": main()
