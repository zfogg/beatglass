"""Verify persisted recovery selection exposes a stable recovery tooltip."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "persistedRecoveryRuns"')
    block = QML[start:start + 2600]
    assert 'ToolTip.text: count > 0' in block
    assert '"Choose a saved analysis run to recover"' in block
    assert 'storageRecovery.selectedRunId' in block
    assert 'storageRecovery.selectRun(currentText)' in block
    print("Issue #76 retryable-runs tooltip contract verified (4 checks)")

if __name__ == "__main__":
    main()
