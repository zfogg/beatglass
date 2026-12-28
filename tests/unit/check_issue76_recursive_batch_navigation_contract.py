"""Verify recursive batch analysis selects the Library tab."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'onClicked: {\n                            navigation.currentIndex = 0\n                            window.clearSelectedAudio()' in QML
    print("Issue #76 recursive batch navigation contract verified")
if __name__ == "__main__": main()
