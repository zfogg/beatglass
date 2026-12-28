"""Contract coverage for the overlay capture recovery status card."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_capture_recovery_status_exposes_no_estimates_boundary() -> None:
    marker = 'objectName: "overlayCaptureRecoveryStatus"'
    snippet = QML[QML.index(marker) - 100 : QML.index(marker) + 1000]
    assert "Monitoring paused · reacquiring selected output" in snippet
    assert "selected output unavailable" in snippet
    assert "no estimates" in snippet
    assert "No new estimates are published while the output is unavailable" in snippet


if __name__ == "__main__":
    test_capture_recovery_status_exposes_no_estimates_boundary()
    print("1 check passed")
