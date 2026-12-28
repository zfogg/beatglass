"""Verify source changes clear stale visualization state before overlay reuse."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    marker = 'clearVisualizationForCaptureState("Selection cleared because the audio source changed; the overlay awaits fresh accepted evidence.")'
    assert QML.count(marker) >= 2
    assert "selectedAudioUrl = url" in QML
    assert "selectedAudioUrl = Qt.resolvedUrl(path)" in QML
    print("Overlay source-change clear contract verified (3 checks)")
if __name__ == "__main__": main()
