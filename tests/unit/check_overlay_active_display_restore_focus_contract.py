"""Contract coverage for active display restoration focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_active_display_restore_announces_and_focuses_retry() -> None:
    assert 'window.focusOverlayRestoredState("DJ overlay display restored; retry is available while native overlay recovery completes.", retryOverlay)' in QML
    assert "window.recoverOverlayAfterDisplayChange()" in QML
if __name__ == "__main__":
    test_active_display_restore_announces_and_focuses_retry()
    print("1 check passed")
