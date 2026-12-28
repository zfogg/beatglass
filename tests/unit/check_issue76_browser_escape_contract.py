"""Verify Escape clears the selected Library source from the browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("Keys.onEscapePressed: { window.clearSelectedAudio(); search.forceActiveFocus() }", "function clearSelectedAudio()"):
        assert marker in QML, marker
    print("Issue #76 browser Escape contract verified (2 checks)")
if __name__ == "__main__": main()
