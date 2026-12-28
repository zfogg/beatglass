"""Contract coverage for display-selection recovery focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_selection_required_uses_availability_focus_workflow() -> None:
    assert 'window.focusOverlayAvailabilityRecovery("DJ overlay recovered; choose a display to re-enable overlay actions.", overlayDisplay)' in QML
if __name__ == "__main__":
    test_selection_required_uses_availability_focus_workflow()
    print("1 check passed")
