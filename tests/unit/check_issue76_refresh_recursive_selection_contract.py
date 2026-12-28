"""Verify catalog refresh clears recursive result selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'if (typeof recursiveResultsView !== "undefined") recursiveResultsView.currentIndex = -1' in QML
    print("Issue #76 refresh recursive selection contract verified")
if __name__ == "__main__": main()
