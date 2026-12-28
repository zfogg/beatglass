"""Contract coverage for hidden-by-user display restoration focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_hidden_restore_focuses_restore_action() -> None:
    assert 'window.focusOverlayRestoredState("DJ overlay display recovered" + hiddenGeometrySummary + "; it remains hidden by user request. Use Restore overlay when ready.", restoreOverlay)' in QML
if __name__ == "__main__":
    test_hidden_restore_focuses_restore_action()
    print("1 check passed")
