"""Contract coverage for the manual recovery pause transition."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_pause_transition_preserves_monitoring_and_focuses_resume() -> None:
    start = QML.index("function stopOverlayRecoveryAttempts")
    snippet = QML[start : QML.index("function quitApplication", start)]
    assert "overlayRecoveryPausedByUser = true" in snippet
    assert "overlayCaptureEvidenceStale = true" in snippet
    assert "window.requestActivate()" in snippet
    assert "resumeOverlayRecovery.forceActiveFocus()" in snippet
    assert "Live evidence is stale until fresh capture arrives." in snippet


if __name__ == "__main__":
    test_pause_transition_preserves_monitoring_and_focuses_resume()
    print("1 check passed")
