"""Verify playback device selection preserves native device identifiers."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    for marker in ("function playbackDeviceIdAt(index, label)", "label.indexOf(\":\")", "Number(label.slice(0, separator))", "window.playbackDeviceIdAt(currentIndex, currentText)"):
        assert marker in QML, marker
    print("Issue #76 playback device identifier contract verified (4 checks)")


if __name__ == "__main__":
    main()
