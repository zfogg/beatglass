"""Executable contract for hidden-by-user monitor recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("if (window.overlayDisplayRecoveryPending)")
    block = QML[start:QML.index("    function forgetUnavailableOverlayDisplay()", start)]
    assert "if (window.overlayHiddenByUser)" in block
    assert "remains hidden by user request" in block
    assert "Use Restore overlay when ready" in block
    assert block.index("overlayHiddenByUser") < block.index("showOverlay()")
    print("Overlay hidden recovery contract verified (4 checks)")


if __name__ == "__main__":
    main()
