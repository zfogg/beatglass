"""Verify recursive analysis submission restores focus to its results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("submitSelectedFiles(paths)", "recursive audio files accepted for analysis.", "recursiveResultsView.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 recursive analysis focus contract verified (3 checks)")
if __name__ == "__main__": main()
