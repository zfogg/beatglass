"""Contract coverage for cohesive recovery focus workflow."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_recovery_focus_helper_unifies_navigation_focus_and_boundary() -> None:
    assert "function focusOverlayRecoveryAction(message)" in QML
    helper = QML[QML.index("function focusOverlayRecoveryAction") : QML.index("function restoreOverlayDisplaySelectionFromBridge")]
    assert "navigation.currentIndex = 1" in helper
    assert "window.requestActivate()" in helper
    assert "resumeOverlayRecovery.forceActiveFocus()" in helper
    assert "window.overlayRecoveryEvidenceLabel" in helper
if __name__ == "__main__":
    test_recovery_focus_helper_unifies_navigation_focus_and_boundary()
    print("1 check passed")
