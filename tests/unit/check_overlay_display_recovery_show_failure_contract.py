"""Executable contract for native show failure during display recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("if (window.overlayDisplayRecoveryPending)")
    block = QML[start:QML.index("    function forgetUnavailableOverlayDisplay()", start)]
    assert "if (!window.overlayBridge.showOverlay())" in block
    assert "window.overlayDisplayRecoveryPending = true" in block
    assert "restoreOverlayFallbackControls" in block
    assert "choose another display or retry" in block
    print("Overlay display recovery show failure contract verified (4 checks)")


if __name__ == "__main__":
    main()
