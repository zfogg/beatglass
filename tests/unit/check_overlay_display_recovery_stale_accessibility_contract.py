"""Contract coverage for stale evidence during display recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_display_recovery_exposes_stale_evidence_accessibly() -> None:
    marker = 'objectName: "overlayDisplayStatus"'
    snippet = QML[QML.index(marker) : QML.index(marker) + 1300]
    assert "recovery pending; live evidence stale" in snippet
    assert "live overlay evidence is stale until the overlay returns" in snippet


if __name__ == "__main__":
    test_display_recovery_exposes_stale_evidence_accessibly()
    print("1 check passed")
