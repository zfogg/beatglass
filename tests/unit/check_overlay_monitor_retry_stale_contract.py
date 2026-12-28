"""Contract coverage for retry monitoring stale-evidence affordance."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_retry_monitor_affordance_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayRetryCapture"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 5200]
    assert "previous evidence is stale until fresh capture" in snippet
    assert "previous evidence is stale until fresh capture arrives." in snippet


if __name__ == "__main__":
    test_retry_monitor_affordance_exposes_stale_boundary()
    print("1 check passed")
