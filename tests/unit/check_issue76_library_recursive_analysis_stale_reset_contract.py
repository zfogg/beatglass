"""Contract checks that recursive analysis invalidates stale evidence."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def main() -> None:
    start = QML.index('objectName: "analyzeRecursiveResults"')
    block = QML[start:QML.index('objectName: "returnToFolderBrowser"', start)]
    assert "const accepted = window.analysisJobBridge.submitSelectedFiles(paths)" in block
    assert "if (accepted > 0)" in block
    assert "clearVisualizationForCaptureState" in block
    assert "Recursive analysis queued" in block
if __name__ == "__main__":
    main()
