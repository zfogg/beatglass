"""Verify Ctrl+R also clears stale Library browser selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Folder contents refreshed from the keyboard; entry selection cleared.' in QML
    print("Issue #76 refresh shortcut selection contract verified")
if __name__ == "__main__": main()
