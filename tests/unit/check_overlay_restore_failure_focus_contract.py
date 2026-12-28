"""Executable contract for focus restoration after overlay restore failures."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    start = QML.index("function reapplyOverlaySettingsAndRestore()")
    block = QML[start:QML.index("    function recoverOverlayAfterDisplayChange()", start)]
    assert block.count("overlayDisplay.forceActiveFocus()") >= 3
    assert "Persisted overlay display is unavailable" in block
    assert "restoreOverlayVisualStateFromBridge()" in block
    print("Overlay restore failure focus contract verified (3 checks)")


if __name__ == "__main__":
    main()
