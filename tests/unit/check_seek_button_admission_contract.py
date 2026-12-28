"""Source contract for click-time seek button admission."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for name, phrase in (("seekBackPlayback", "Seek backward is no longer available"), ("seekForwardPlayback", "Seek forward is no longer available")):
        start = QML.index(f'objectName: "{name}"')
        source = QML[start:start + 900]
        assert 'state !== "Stopped"' in source, name
        assert "seek(" in source, name
        assert phrase in source, name
    print("seek button admission contract: 2 controls verified")

if __name__ == "__main__":
    main()
