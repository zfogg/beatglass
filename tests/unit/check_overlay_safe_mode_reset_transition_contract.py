"""Contract coverage for deterministic safe-mode reset transition."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_safe_mode_reset_restores_page_focus_and_boundary() -> None:
    start = QML.index("function resetOverlayRecoveryAttempts")
    snippet = QML[start : QML.index("function stopOverlayRecoveryAttempts", start)]
    assert "overlayRecoveryAttemptCount = 0" in snippet
    assert "window.show()" in snippet
    assert "window.requestActivate()" in snippet
    assert "retryOverlay.forceActiveFocus()" in snippet
    assert "Live evidence remains stale until fresh capture arrives." in snippet
if __name__ == "__main__":
    test_safe_mode_reset_restores_page_focus_and_boundary()
    print("1 check passed")
