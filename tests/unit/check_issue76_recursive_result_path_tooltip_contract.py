"""Verify recursive rows expose their source path in a tooltip."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'ToolTip.text: path' in QML
    print("Issue #76 recursive result path tooltip contract verified")
if __name__ == "__main__": main()
