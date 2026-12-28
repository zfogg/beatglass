"""Contract coverage for truthful safe-mode overlay status."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_safe_mode_status_explains_stale_evidence_and_recovery() -> None:
    assert 'objectName: "overlaySafeModeStatus"' in QML
    assert "monitoring continues without the native overlay" in QML
    assert "live overlay evidence is stale until the overlay is restored" in QML
    assert 'objectName: "clearOverlaySafeMode"' in QML


if __name__ == "__main__":
    test_safe_mode_status_explains_stale_evidence_and_recovery()
    print("1 check passed")
