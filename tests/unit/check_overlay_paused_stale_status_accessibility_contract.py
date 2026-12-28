"""Contract coverage for paused overlay recovery stale status."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_paused_recovery_status_exposes_stale_evidence() -> None:
    marker = 'objectName: "overlayRecoveryPausedStatus"'
    snippet = QML[QML.index(marker) - 100 : QML.index(marker) + 800]
    assert "live overlay evidence stale" in snippet
    assert "live overlay evidence is stale until recovery succeeds" in snippet


if __name__ == "__main__":
    test_paused_recovery_status_exposes_stale_evidence()
    print("1 check passed")
