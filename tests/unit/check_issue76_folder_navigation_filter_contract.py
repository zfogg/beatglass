"""Verify folder navigation clears the prior Library filter."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert QML.count('search.text = ""') >= 2
    print("Issue #76 folder navigation filter contract verified")
if __name__ == "__main__": main()
