"""Verify selected-track analysis exposes a retry action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"selectedAnalysisRetry\"", "window.analysisJobBridge.canRetry", "Retry selected analysis", "window.retryVisualizationAnalysis()"):
        assert marker in QML, marker
    print("Issue #76 selected analysis retry action contract verified (4 checks)")
if __name__ == "__main__": main()
