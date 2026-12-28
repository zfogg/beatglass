"""Verify the Library folder chooser opens at the current folder."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'currentFolder: window.browseFolder' in QML
    print("Issue #76 folder dialog location contract verified")
if __name__ == "__main__": main()
