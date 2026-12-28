"""Verify parent-folder navigation announces and restores browser focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("window.browseFolder = files.parentFolder", "Moved to the parent Library folder", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 parent folder focus contract verified (3 checks)")
if __name__ == "__main__": main()
