"""Verify keyboard activation works in recursive Library results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Keys.onReturnPressed: { if (currentIndex >= 0) currentItem.click(); event.accepted = true }' in QML
    assert 'Keys.onEnterPressed:' in QML and 'Keys.onSpacePressed:' in QML
    print("Issue #76 recursive keyboard activation contract verified")
if __name__ == "__main__": main()
