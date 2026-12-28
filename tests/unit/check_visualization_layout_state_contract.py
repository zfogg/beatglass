"""Verify compact/expanded visualization layout is exposed accessibly."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "visualizationLayoutState"')
    block = QML[start:start + 700]
    for marker in ("Compact visualization layout", "Expanded visualization layout", "Accessible.role: Accessible.Status", "window.compactHeader"):
        assert marker in block, marker
    print("Visualization layout state contract verified (4 checks)")

if __name__ == "__main__":
    main()
