"""Contract coverage for stale overlay summary review action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_summary_review_exposes_stale_boundary() -> None:
    marker = 'objectName: "overlaySettingsSummaryReviewAction"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1300]
    assert "live evidence stale until fresh capture" in snippet
    assert "live overlay evidence is stale until fresh capture" in snippet
if __name__ == "__main__":
    test_summary_review_exposes_stale_boundary()
    print("1 check passed")
