"""Verify selecting the latest source exposes a persistent status."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    assert 'property string latestPublishedSourceSelectionStatus: ""' in QML
    assert 'objectName: "latestPublishedSourceSelectionStatus"' in QML
    assert 'window.latestPublishedSourceSelectionStatus = "Selected latest published source: " + window.selectedName' in QML
    print("Issue #76 latest source selection status contract verified")


if __name__ == "__main__":
    main()
