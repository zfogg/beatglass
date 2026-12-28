"""Executable contract for persisted display restore failure feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function reapplyOverlaySettingsAndRestore()")
    block = QML[start:QML.index("    function recoverOverlayAfterDisplayChange()", start)]
    for fragment in ("moveToScreen(window.overlayBridge.screenIndex)", "overlayDisplayRecoveryPending = true", "Persisted overlay display is unavailable", "choose another display"):
        assert fragment in block, f"missing contract fragment: {fragment}"
    print("Overlay display restore failure contract verified (4 checks)")


if __name__ == "__main__":
    main()
