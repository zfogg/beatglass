"""Verify recursive catalog items participate in keyboard focus traversal."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert "required property bool folder" in QML
    assert "activeFocusOnTab: true" in QML
    print("Issue #76 recursive item focus contract verified")
if __name__ == "__main__": main()
