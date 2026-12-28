"""Verify Ctrl+R refreshes the focused Library folder."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    assert 'objectName: "libraryRefreshShortcut"' in QML
    assert 'sequence: "Ctrl+R"' in QML
    assert 'files.refresh(); window.refreshCatalog()' in QML
    print("Issue #76 Library refresh shortcut contract verified")


if __name__ == "__main__":
    main()
