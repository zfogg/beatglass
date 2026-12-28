"""Source contract for keyboard-reachable output device selection."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "outputDevice"')
    source = QML[start:start + 700]
    assert "activeFocusOnTab: true" in source
    assert "Accessible.role: Accessible.ComboBox" in source
    assert "Output device" in source
    print("output device keyboard contract: verified")

if __name__ == "__main__":
    main()
