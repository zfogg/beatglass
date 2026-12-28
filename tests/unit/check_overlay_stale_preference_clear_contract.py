"""Executable contract for clearing stale display preferences."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function persistOverlayDisplaySelection(index, name)")
    block = QML[start:QML.index("        if (!window.overlayBridge.moveToScreen", start)]
    assert "overlayPreferredScreenIndex = -1" in block
    assert 'overlayPreferredDisplayName = ""' in block
    assert "Overlay display selection is stale" in block
    print("Overlay stale preference clear contract verified (3 checks)")


if __name__ == "__main__":
    main()
