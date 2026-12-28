"""Contract coverage for paused display restoration focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_paused_display_restore_uses_availability_focus_helper() -> None:
    assert 'window.focusOverlayAvailabilityRecovery("DJ overlay display restored; recovery remains paused until Resume recovery is chosen.", resumeOverlayRecovery)' in QML
    assert "if (!window.overlayRecoveryPausedByUser)" in QML
if __name__ == "__main__":
    test_paused_display_restore_uses_availability_focus_helper()
    print("1 check passed")
