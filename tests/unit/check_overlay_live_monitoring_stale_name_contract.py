"""Contract coverage for live monitoring stale-state naming."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_live_monitoring_name_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayLiveMonitoringState"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1100]
    assert "evidence stale until fresh capture" in snippet


if __name__ == "__main__":
    test_live_monitoring_name_exposes_stale_boundary()
    print("1 check passed")
