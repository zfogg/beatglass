"""Contract coverage for display-loss recovery focus transition."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_display_loss_marks_stale_and_uses_recovery_focus() -> None:
    start = QML.index("function onScreensChanged")
    snippet = QML[start : QML.index("else {", start)]
    assert "overlayDisplayRecoveryPending = true" in snippet
    assert "overlayDisplaySelectionRequired = true" in snippet
    assert "overlayCaptureEvidenceStale = true" in snippet
    assert "focusOverlayAvailabilityRecovery" in snippet
if __name__ == "__main__":
    test_display_loss_marks_stale_and_uses_recovery_focus()
    print("1 check passed")
