"""Verify overlay settings provide a truthful start/stop monitoring action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayMonitoringAction"')
    block = QML[start:start + 1800]
    for marker in ("Stop overlay monitoring", "Start overlay monitoring", "captureMonitorBridge.start()", "captureMonitorBridge.stop()", "accepted output data"):
        assert marker in block, marker
    print("Overlay monitoring action contract verified (5 checks)")

if __name__ == "__main__":
    main()
