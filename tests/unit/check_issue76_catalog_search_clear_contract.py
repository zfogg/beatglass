"""Verify Escape clears the catalog filter and restores browser focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("Keys.onEscapePressed", 'text = ""', "browser.forceActiveFocus()", "Library filter cleared; all folder entries are visible."):
        assert marker in QML, marker
    print("Issue #76 catalog search clear contract verified (4 checks)")
if __name__ == "__main__": main()
