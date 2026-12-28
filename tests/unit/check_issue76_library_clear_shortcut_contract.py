"""Verify Ctrl+Alt+Backspace clears the selected Library source."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"libraryClearShortcut\"", "sequence: \"Ctrl+Alt+Backspace\"", "window.clearSelectedAudio(); search.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 Library clear shortcut contract verified (3 checks)")
if __name__ == "__main__": main()
