"""Verify recursive batch announcements include aggregate status."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'status " + window.analysisJobBridge.status + ".' in QML
    print("Issue #76 recursive batch status contract verified")
if __name__ == "__main__": main()
