"""Source contract for output endpoint empty-state accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "endpointEmptyState"')
    source = QML[start:start + 700]
    assert "Accessible.value: text" in source
    assert "Accessible.role: Accessible.Status" in source
    assert "Refresh after connecting an output device" in source
    print("endpoint empty-state accessibility contract: verified")

if __name__ == "__main__":
    main()
