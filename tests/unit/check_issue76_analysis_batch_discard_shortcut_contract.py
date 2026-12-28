"""Verify keyboard batch discard is gated and announced."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"analysisBatchDiscardShortcut\"", "sequence: \"Ctrl+Alt+Shift+D\"", "window.analysisJobBridge.discardBatch()", "Analysis batch recovery discarded from the keyboard"):
        assert marker in QML, marker
    print("Issue #76 analysis batch discard shortcut contract verified (4 checks)")
if __name__ == "__main__": main()
