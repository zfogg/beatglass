"""Verify accepting a Library filter selects the Library tab."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'onAccepted: { navigation.currentIndex = 0; window.announceVisualizationRecovery' in QML
    print("Issue #76 search accept navigation contract verified")
if __name__ == "__main__": main()
