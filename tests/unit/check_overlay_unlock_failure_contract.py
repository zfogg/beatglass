"""Executable contract for native unlock failure handling."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function unlockOverlayAndRestoreFocus()")
    block = QML[start:QML.index("    function reapplyOverlaySettingsAndRestore()", start)]
    for fragment in ("if (!window.overlayBridge.setClickThrough(false))", "could not be unlocked", "return false", "DJ overlay unlocked"):
        assert fragment in block, f"missing contract fragment: {fragment}"
    print("Overlay unlock failure contract verified (4 checks)")


if __name__ == "__main__":
    main()
