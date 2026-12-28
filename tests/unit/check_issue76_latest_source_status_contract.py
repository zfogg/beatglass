"""Verify latest published source action exposes actionable status."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()


def main() -> None:
    marker = 'objectName: "selectLatestPublishedSource"'
    start = QML.index(marker)
    block = QML[start : start + 900]
    assert "activeFocusOnTab: true" in block
    assert 'Accessible.value: enabled ? "available; " + window.analysisJobBridge.batchLastSource' in block
    print("Issue #76 latest source status contract verified")


if __name__ == "__main__":
    main()
