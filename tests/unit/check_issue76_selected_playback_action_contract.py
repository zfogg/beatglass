"""Verify the Library selected-track playback action is wired and accessible."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


def main() -> None:
    root = Path(__file__).resolve().parents[2]
    qml = read_desktop_qml(root)
    start = qml.index('objectName: "playSelectedTrack"')
    block = qml[start : start + 900]
    checks = (
        'objectName: "playSelectedTrack"',
        'Accessible.name: "Play selected Library track"',
        "window.playSelectedLibraryTrack()",
        "window.selectedAudioUrl",
        "playSelectedTrack.forceActiveFocus()",
    )
    for marker in checks:
        assert marker in block, marker
    print(f"Selected playback action contract verified ({len(checks)} checks)")


if __name__ == "__main__":
    main()
