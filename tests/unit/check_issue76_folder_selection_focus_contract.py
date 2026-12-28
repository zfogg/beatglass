"""Verify folder selection announces and returns focus to the browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("window.browseFolder = selectedFolder", "Library folder selected; choose an audio file", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 folder selection focus contract verified (3 checks)")
if __name__ == "__main__": main()
