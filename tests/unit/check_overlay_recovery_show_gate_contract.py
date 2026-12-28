"""Executable contract for show failure selection gating."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    function_start = QML.index("function recoverOverlayAfterDisplayChange()")
    start = QML.index("if (!window.overlayBridge.showOverlay())", function_start)
    block = QML[start:QML.index("            }", start)]
    assert "overlayDisplayRecoveryPending = true" in block
    assert "overlayDisplaySelectionRequired = true" in block
    assert "restoreOverlayFallbackControls" in block
    print("Overlay recovery show gate contract verified (3 checks)")


if __name__ == "__main__":
    main()
