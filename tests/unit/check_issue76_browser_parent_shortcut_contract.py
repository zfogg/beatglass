"""Verify Backspace navigates the Library browser to its parent folder."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    assert "Keys.onBackspacePressed:" in QML
    assert 'window.browseFolder = files.parentFolder' in QML
    assert 'browser.currentIndex = -1' in QML
    print("Issue #76 browser parent shortcut contract verified")


if __name__ == "__main__":
    main()
