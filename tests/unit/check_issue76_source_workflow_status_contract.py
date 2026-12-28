"""Verify selected-source status includes playback and analysis state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"sourceWorkflowStatus\"", "Source workflow · playback:", "· analysis: ", "window.analysisJobBridge ? window.analysisJobBridge.status"):
        assert marker in QML, marker
    print("Issue #76 source workflow status contract verified (4 checks)")
if __name__ == "__main__": main()
