"""Verify catalog search reports matches and returns focus to the browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("onAccepted: { window.announceVisualizationRecovery(files.count + \" Library entries match the filter.\")", "browser.forceActiveFocus()"):
        assert marker in QML, marker
    print("Issue #76 catalog search focus contract verified (2 checks)")
if __name__ == "__main__": main()
