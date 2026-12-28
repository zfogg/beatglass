"""Contract coverage for paused display recovery stale boundary."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_paused_display_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayRecoveryPausedDisplayStatus"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 950]
    assert "live evidence stale until fresh capture" in snippet
    assert "live evidence is stale until fresh capture arrives" in snippet
if __name__ == "__main__":
    test_paused_display_exposes_stale_boundary()
    print("1 check passed")
