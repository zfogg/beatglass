"""Contract coverage for stale display-selection recovery failures."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_forget_and_persist_failures_use_stale_transition() -> None:
    forget = QML[QML.index("function forgetUnavailableOverlayDisplay") : QML.index("function persistOverlayDisplaySelection", QML.index("function forgetUnavailableOverlayDisplay"))]
    assert "markOverlayRecoveryStale" in forget
    persist = QML[QML.index("function persistOverlayDisplaySelection") : QML.index("function", QML.index("function persistOverlayDisplaySelection") + 10)]
    assert "markOverlayRecoveryStale" in persist
if __name__ == "__main__":
    test_forget_and_persist_failures_use_stale_transition()
    print("1 check passed")
