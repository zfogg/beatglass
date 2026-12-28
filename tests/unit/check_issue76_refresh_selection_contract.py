"""Verify refreshing the Library clears stale browser selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'browser.currentIndex = -1' in QML
    assert 'entry selection cleared' in QML
    print("Issue #76 refresh selection contract verified")
if __name__ == "__main__": main()
