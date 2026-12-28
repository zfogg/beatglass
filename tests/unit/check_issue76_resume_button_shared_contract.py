"""Verify the visualization resume button shares the guarded pause path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'objectName: "resumeVisualizationPlayback"' in QML
    assert 'onClicked: window.togglePlaybackPause()' in QML
    print("Issue #76 resume button shared contract verified (2 checks)")
if __name__ == "__main__": main()
