"""Verify empty-state folder recovery selects the Library tab."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'navigation.currentIndex = 0; window.announceVisualizationRecovery("Choose a Library folder dialog opened from the empty state.")' in QML
    print("Issue #76 empty choose navigation contract verified")
if __name__ == "__main__": main()
