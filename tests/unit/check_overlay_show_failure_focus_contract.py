"""Executable contract for focus after native overlay show failure."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("if (!window.overlayBridge.showOverlay())")
    block = QML[start:QML.index("        }", start)]
    assert "overlayDisplayRecoveryPending = true" in block
    assert "restoreOverlayFallbackControls" in block
    assert "overlayDisplay.forceActiveFocus()" in block
    print("Overlay show failure focus contract verified (3 checks)")


if __name__ == "__main__":
    main()
