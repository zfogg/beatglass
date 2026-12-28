"""Verify the overlay exposes truthful live-monitoring state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayLiveMonitoringState"')
    block = QML[start:start + 1200]
    for marker in (
        'window.liveBridge.status',
        'status === "Tracking"',
        'live estimates updating',
        'monitored combined output',
        'Accessible.role: Accessible.Status',
    ):
        assert marker in block, marker
    print("Overlay live-monitoring state contract verified (5 checks)")

if __name__ == "__main__":
    main()
