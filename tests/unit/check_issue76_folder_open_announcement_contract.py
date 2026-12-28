"""Verify opening a Library folder announces the destination."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Opened Library folder " + files.get(index, "fileName")' in QML
    print("Issue #76 folder open announcement contract verified")
if __name__ == "__main__": main()
