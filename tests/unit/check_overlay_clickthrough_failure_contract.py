"""Executable contract for native click-through failure feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    for fragment in ("const requestedClickThrough = checked", "window.overlayBridge.setClickThrough(requestedClickThrough)", "if (checked !== requestedClickThrough)", "could not change input mode"):
        assert fragment in QML, f"missing contract fragment: {fragment}"
    print("Overlay click-through failure contract verified (4 checks)")


if __name__ == "__main__":
    main()
