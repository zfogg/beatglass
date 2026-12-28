"""Contract coverage for a missing saved overlay display."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_missing_saved_display_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayMissingDisplayRecovery"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1000]
    assert "live overlay evidence stale" in snippet
    assert "Live overlay evidence is stale while the saved display is missing" in snippet
    assert "monitoring continues in the control window" in snippet


if __name__ == "__main__":
    test_missing_saved_display_exposes_stale_boundary()
    print("1 check passed")
