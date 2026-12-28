"""Contract coverage for stale final display restore retry."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_final_restore_failure_returns_to_stale_selection_recovery() -> None:
    start = QML.index("function persistOverlayDisplaySelection")
    snippet = QML[start : start + 3000]
    assert "markOverlayRecoveryStale" in snippet
    assert "overlayDisplaySelectionRequired = true" in snippet
    assert "overlayDisplay.forceActiveFocus()" in snippet
if __name__ == "__main__":
    test_final_restore_failure_returns_to_stale_selection_recovery()
    print("1 check passed")
