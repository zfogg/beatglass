"""Contract coverage for visible overlay monitoring semantics."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_visible_overlay_status_explains_live_evidence() -> None:
    marker = 'objectName: "overlayVisibilityStatus"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1000]
    assert "Hide overlay preserves monitoring and live evidence" in snippet


if __name__ == "__main__":
    test_visible_overlay_status_explains_live_evidence()
    print("1 check passed")
