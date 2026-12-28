"""Verify selected source status exposes actionable analysis state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    for marker in ("objectName: \"sourceWorkflowStatus\"", "analysis: ", "in progress", "status === \"Complete\"", "retry available"):
        assert marker in QML, marker
    print("Issue #76 source workflow action status contract verified (5 checks)")
if __name__ == "__main__": main()
