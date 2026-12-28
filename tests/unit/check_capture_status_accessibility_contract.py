"""Source contract for live capture and overlay telemetry statuses."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for name in ("overlayTempo", "overlayHarmony", "overlayCaptureStatus", "captureStatus"):
        start = QML.index(f'objectName: "{name}"')
        source = QML[start:QML.find("\n", start) + 1]
        assert "Accessible.value:" in source, name
        assert "Accessible.role: Accessible.Status" in source, name
    print("capture status accessibility contract: 4 statuses verified")

if __name__ == "__main__":
    main()
