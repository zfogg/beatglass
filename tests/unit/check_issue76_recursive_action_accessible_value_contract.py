"""Verify the recursive catalog action exposes availability."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Accessible.value: enabled ? "available" : "choose a folder first"' in QML
    print("Issue #76 recursive action accessible value contract verified")
if __name__ == "__main__": main()
