"""Verify clearing Library selection resets analysis state and focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("function clearSelectedAudio()", "window.selectedAudioUrl = \"\"", "window.clearVisualizationForCaptureState", "Library selection cleared; choose another source for fresh analysis.", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 clear selection recovery contract verified (5 checks)")
if __name__ == "__main__": main()
