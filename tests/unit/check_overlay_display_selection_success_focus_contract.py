"""Contract coverage for successful display selection recovery focus."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)
def test_selection_success_focuses_settings_review() -> None:
    assert 'window.focusOverlayRestoredState("DJ overlay display selection persisted for " + name + "; Show, Restore, and Reapply actions are enabled.", overlaySettingsRetentionReviewAction)' in QML
if __name__ == "__main__":
    test_selection_success_focuses_settings_review()
    print("1 check passed")
