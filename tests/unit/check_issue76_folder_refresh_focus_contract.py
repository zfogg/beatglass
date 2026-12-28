"""Verify folder refresh returns focus to the Library browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Folder contents refreshed.' in QML
    assert 'window.refreshCatalog(); window.announceVisualizationRecovery("Folder contents refreshed."); browser.forceActiveFocus()' in QML
    print("Issue #76 folder refresh focus contract verified (2 checks)")
if __name__ == "__main__": main()
