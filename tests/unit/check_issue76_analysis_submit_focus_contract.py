"""Verify analysis submission preserves focus on its recovery action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"analyzeSelectedAudio\"", "submitSelectedFile(window.selectedAudioUrl.toLocalFile())", "analyzeSelectedAudio.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 analysis submit focus contract verified (3 checks)")
if __name__ == "__main__": main()
