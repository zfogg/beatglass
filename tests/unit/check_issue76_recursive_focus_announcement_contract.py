"""Verify the recursive results focus shortcut announces its transition."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Recursive Library results focused.' in QML
    print("Issue #76 recursive focus announcement contract verified")
if __name__ == "__main__": main()
