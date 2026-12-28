"""Source contract for playback recovery diagnostics."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for name in ("nativePlaybackError", "playbackSeekLimitation", "playbackSelectionStatus", "playbackUnavailable"):
        start = QML.index(f'objectName: "{name}"')
        source = QML[start:QML.find("\n", start) + 1]
        if name == "playbackUnavailable":
            source = QML[start:start + 500]
        assert "Accessible.value:" in source, name
        assert "Accessible.role: Accessible.Status" in source, name
    print("playback recovery accessibility contract: 4 statuses verified")

if __name__ == "__main__":
    main()
