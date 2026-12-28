"""Source contract for DJ telemetry statuses."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for marker in ("DJ monitoring status:", 'Accessible.name: "DJ estimates"'):
        start = QML.index(marker)
        source = QML[start:start + 350]
        assert "Accessible.value:" in source, marker
        assert "Accessible.role: Accessible.Status" in source, marker
    print("DJ telemetry accessibility contract: 2 statuses verified")

if __name__ == "__main__":
    main()
