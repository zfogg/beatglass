"""Contract coverage for unavailable overlay stale evidence."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_unavailable_overlay_status_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayUnavailable"'
    snippet = QML[QML.index(marker) - 200 : QML.index(marker) + 600]
    assert "live overlay evidence stale" in snippet
    assert "Live overlay evidence is stale" in snippet
    assert "monitoring continues in the control window" in snippet


if __name__ == "__main__":
    test_unavailable_overlay_status_exposes_stale_boundary()
    print("1 check passed")
