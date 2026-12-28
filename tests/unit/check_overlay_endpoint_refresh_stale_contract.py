"""Contract coverage for endpoint refresh during capture recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_endpoint_refresh_exposes_stale_capture_boundary() -> None:
    marker = 'text: "Refresh overlay endpoint"'
    snippet = QML[QML.index(marker) - 100 : QML.index(marker) + 1200]
    assert "live evidence stale" in snippet
    assert "Live overlay evidence is stale until fresh capture arrives" in snippet


if __name__ == "__main__":
    test_endpoint_refresh_exposes_stale_capture_boundary()
    print("1 check passed")
