"""Executable contract for stale display selection feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function persistOverlayDisplaySelection(index, name)")
    block = QML[start:QML.index("        if (!window.overlayBridge.moveToScreen", start)]
    assert "selection is stale" in block
    assert "choose an available display" in block
    assert "overlayDisplaySelectionRequired = true" in block
    print("Overlay stale selection announcement contract verified (3 checks)")


if __name__ == "__main__":
    main()
