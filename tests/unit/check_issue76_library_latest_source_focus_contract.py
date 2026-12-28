"""Verify the latest published source action has a keyboard focus path."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    assert 'objectName: "libraryLatestPublishedSourceFocusShortcut"' in QML
    assert 'onActivated: window.focusLibraryLatestPublishedSource()' in QML
    assert 'function focusLibraryLatestPublishedSource()' in QML
    assert 'selectLatestPublishedSource.forceActiveFocus()' in QML
    print("Issue #76 latest published source focus contract verified")


if __name__ == "__main__":
    main()
