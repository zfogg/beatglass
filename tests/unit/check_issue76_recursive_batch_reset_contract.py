"""Verify recursive batch analysis clears stale selected audio."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'onClicked: {\n                            window.clearSelectedAudio()\n                            const paths = []' in QML
    print("Issue #76 recursive batch reset contract verified")
if __name__ == "__main__": main()
