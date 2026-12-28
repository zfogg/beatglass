"""Verify keyboard batch retry is gated and result-aware."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"analysisBatchRetryShortcut\"", "sequence: \"Ctrl+Alt+B\"", "window.analysisJobBridge.retryBatch()", "Analysis batch retry queued from the keyboard", "Analysis batch retry was rejected"):
        assert marker in QML, marker
    print("Issue #76 analysis batch retry shortcut contract verified (5 checks)")
if __name__ == "__main__": main()
