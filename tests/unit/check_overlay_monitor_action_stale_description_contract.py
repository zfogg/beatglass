"""Contract coverage for monitoring action stale description."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_monitor_action_description_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayMonitoringAction"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 3600]
    assert "Live overlay evidence is stale until fresh capture arrives" in snippet


if __name__ == "__main__":
    test_monitor_action_description_exposes_stale_boundary()
    print("1 check passed")
