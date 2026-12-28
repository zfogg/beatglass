"""Executable contract for shared overlay fallback focus."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function restoreOverlayFallbackControls(reason)")
    block = QML[start:QML.index("    function showOverlayAndHideControls()", start)]
    for fragment in ("window.show()", "window.requestActivate()", "overlayDisplay.forceActiveFocus()"):
        assert fragment in block, f"missing contract fragment: {fragment}"
    print("Overlay fallback helper focus contract verified (3 checks)")


if __name__ == "__main__":
    main()
