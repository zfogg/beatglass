"""Verify native playback retry reports a user-visible recovery result."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    for marker in (
        "function retryNativePlaybackOutput()",
        "const retried = window.playbackBridge.retryNative()",
        "Native playback output recovered",
        "Native playback output retry failed",
        "onClicked: window.retryNativePlaybackOutput()",
    ):
        assert marker in QML, marker
    print("Issue #76 native playback retry contract verified (5 checks)")


if __name__ == "__main__":
    main()
