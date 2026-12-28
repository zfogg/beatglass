"""Verify visualization resume shortcut reports the bridge result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"visualizationResumeShortcut\"", "const resumed = window.playbackBridge.resume()", "Playback resume from keyboard shortcut failed"):
        assert marker in QML, marker
    print("Issue #76 visualization resume result contract verified (3 checks)")
if __name__ == "__main__": main()
