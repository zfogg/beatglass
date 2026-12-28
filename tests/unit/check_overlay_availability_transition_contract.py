"""Contract coverage for native overlay availability transitions."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_overlay_unavailable_marks_stale_and_focuses_retry() -> None:
    start = QML.index("function onAvailableChanged()")
    snippet = QML[start : QML.index("Connections {", start + 20)]
    assert "overlayDisplayRecoveryPending = true" in snippet
    assert "overlayCaptureEvidenceStale = true" in snippet
    assert "Live evidence is stale until fresh capture arrives." in snippet
    assert "retryOverlay.forceActiveFocus()" in snippet
if __name__ == "__main__":
    test_overlay_unavailable_marks_stale_and_focuses_retry()
    print("1 check passed")
