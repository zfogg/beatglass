"""Verify the selected Library track has an explicit playback reopen path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    for marker in (
        "function reopenSelectedPlayback()",
        "openSource(window.selectedAudioUrl, nextEpoch)",
        "replaceSource(window.selectedAudioUrl, nextEpoch)",
        'objectName: "reopenSelectedPlayback"',
        "Selected Library track reopened",
    ):
        assert marker in QML, marker
    print("Issue #76 selected playback reopen contract verified (5 checks)")


if __name__ == "__main__":
    main()
