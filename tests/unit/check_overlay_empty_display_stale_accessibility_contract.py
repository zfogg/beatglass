"""Contract coverage for no-display overlay recovery messaging."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_empty_display_state_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayDisplayEmptyState"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 600]
    assert "Live overlay evidence is stale while no display is available" in snippet
    assert "monitoring continues in the control window" in snippet


if __name__ == "__main__":
    test_empty_display_state_exposes_stale_boundary()
    print("1 check passed")
