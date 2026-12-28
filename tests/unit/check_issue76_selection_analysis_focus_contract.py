"""Verify selecting a Library source moves focus to its analysis action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("selectedAudioUrl = url", "analyzeSelectedAudio.forceActiveFocus()", "prior analysis presentation is stale"):
        assert marker in QML, marker
    print("Issue #76 selection analysis focus contract verified (3 checks)")
if __name__ == "__main__": main()
