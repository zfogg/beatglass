"""Source contract for visualization recovery and handoff statuses."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for marker in ("Visualization interaction hint", "Visualization selection reset status", "Visualization analysis handoff:", "Visualization playback epoch feedback:"):
        start = QML.index(marker)
        source = QML[start:start + 500]
        assert "Accessible.value:" in source, marker
        assert "Accessible.role: Accessible.Status" in source, marker
    print("visualization recovery status contract: 4 statuses verified")

if __name__ == "__main__":
    main()
