"""Verify discarding a batch returns focus to live status."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'discardAnalysisBatchButton.forceActiveFocus() } analysisBatchStatus.forceActiveFocus()' in QML
    print("Issue #76 batch discard status focus contract verified")
if __name__ == "__main__": main()
