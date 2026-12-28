"""Verify keyboard bulk recovery discard is gated and announced."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"bulkRecoveryDiscardShortcut\"", "sequence: \"Ctrl+Alt+Shift+A\"", "storageRecovery.discardRuns(storageRecovery.retryableRunIds)", "All saved recovery runs discarded from the keyboard"):
        assert marker in QML, marker
    print("Issue #76 bulk recovery discard shortcut contract verified (4 checks)")
if __name__ == "__main__": main()
