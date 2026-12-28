"""Contract coverage for stale estimate readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_estimate_readiness_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlayDataReadiness"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1250]
    assert "evidence stale until fresh capture" in snippet
    assert "accepted snapshot is stale until fresh capture arrives" in snippet


if __name__ == "__main__":
    test_estimate_readiness_exposes_stale_boundary()
    print("1 check passed")
