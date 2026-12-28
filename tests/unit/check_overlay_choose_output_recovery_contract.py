"""Contract coverage for choosing an output during overlay capture recovery."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def test_choose_output_action_routes_focus_to_endpoint_selector() -> None:
    marker = 'objectName: "chooseOverlayOutput"'
    snippet = QML[QML.index(marker) - 100 : QML.index(marker) + 2200]
    assert 'text: "Choose output"' in snippet
    assert "current estimates remain unavailable until fresh output is accepted" in snippet
    assert "endpointSelector.forceActiveFocus()" in snippet


if __name__ == "__main__":
    test_choose_output_action_routes_focus_to_endpoint_selector()
    print("1 check passed")
