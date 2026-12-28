"""Source contract for keyboard-reachable overlay display selection."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "overlayDisplay"')
    source = QML[start:start + 700]
    assert "activeFocusOnTab: true" in source
    assert "Accessible.role: Accessible.ComboBox" in source
    assert "persistOverlayDisplaySelection" in QML[start:start + 1400]
    print("overlay display keyboard contract: verified")

if __name__ == "__main__":
    main()
