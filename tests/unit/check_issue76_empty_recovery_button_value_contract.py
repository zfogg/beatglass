"""Verify the empty-state recovery button exposes its action state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Accessible.value: "Recovery action available"' in QML
    print("Issue #76 empty recovery button value contract verified")
if __name__ == "__main__": main()
