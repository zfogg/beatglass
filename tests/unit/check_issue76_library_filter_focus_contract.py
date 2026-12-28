"""Verify Ctrl+L focuses and selects the Library filter."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    assert 'objectName: "libraryFilterFocusShortcut"' in QML
    assert 'sequence: "Ctrl+L"' in QML
    assert 'search.forceActiveFocus(); search.selectAll()' in QML
    print("Issue #76 Library filter focus contract verified")


if __name__ == "__main__":
    main()
