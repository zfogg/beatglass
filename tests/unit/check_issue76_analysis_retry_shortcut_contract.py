"""Verify keyboard analysis retry is gated and routed through the shared path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"analysisRetryShortcut\"", "sequence: \"Ctrl+Alt+Y\"", "window.analysisJobBridge.canRetry", "onActivated: window.retryVisualizationAnalysis()"):
        assert marker in QML, marker
    print("Issue #76 analysis retry shortcut contract verified (4 checks)")
if __name__ == "__main__": main()
