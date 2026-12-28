"""Verify recursive batch accessibility text states its bound."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'queue up to two of the first available recursive audio results' in QML
    print("Issue #76 recursive batch bound accessibility contract verified")
if __name__ == "__main__": main()
