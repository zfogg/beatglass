"""Contract coverage for in-progress overlay retry stale status."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_attempt_status_exposes_stale_evidence() -> None:
    marker = 'objectName: "overlayRecoveryAttemptStatus"'
    snippet = QML[QML.index(marker) - 100 : QML.index(marker) + 800]
    assert "live overlay evidence stale" in snippet
    assert "live overlay evidence is stale until the overlay is restored" in snippet


if __name__ == "__main__":
    test_attempt_status_exposes_stale_evidence()
    print("1 check passed")
