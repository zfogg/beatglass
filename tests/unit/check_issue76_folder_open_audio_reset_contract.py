"""Verify opening a folder clears selected audio."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'if (files.isFolder(index)) {\n            window.clearSelectedAudio()' in QML
    print("Issue #76 folder open audio reset contract verified")
if __name__ == "__main__": main()
