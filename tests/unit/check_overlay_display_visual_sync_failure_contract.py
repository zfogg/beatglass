"""Contract coverage for stale visual/settings sync failures."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_visual_and_sync_failures_use_stale_transition() -> None:
    start = QML.index("function persistOverlayDisplaySelection")
    snippet = QML[start : start + 2600]
    assert snippet.count("markOverlayRecoveryStale") >= 3
    assert "overlayDisplaySelectionRequired = true" in snippet
if __name__ == "__main__":
    test_visual_and_sync_failures_use_stale_transition()
    print("1 check passed")
