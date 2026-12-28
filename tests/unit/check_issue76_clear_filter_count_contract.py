"""Verify clearing the Library filter announces the visible count."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Library filter cleared; " + files.count + " folder entries are visible.' in QML
    print("Issue #76 clear filter count contract verified")
if __name__ == "__main__": main()
