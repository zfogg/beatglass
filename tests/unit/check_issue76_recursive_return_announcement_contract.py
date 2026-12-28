"""Verify the recursive return shortcut announces its focus transition."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'libraryRecursiveReturnShortcut' in QML
    assert 'window.announceVisualizationRecovery("Returned to the current folder browser.")' in QML
    print("Issue #76 recursive return announcement contract verified")
if __name__ == "__main__": main()
